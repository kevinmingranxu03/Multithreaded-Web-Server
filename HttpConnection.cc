/*
 * Copyright ©2024 Hannah C. Tang.  All rights reserved.  Permission is
 * hereby granted to students registered for University of Washington
 * CSE 333 for use solely during Spring Quarter 2024 for purposes of
 * the course.  No other use, copying, distribution, or modification
 * is permitted without prior written consent. Copyrights for
 * third-party components of this work must be honored.  Instructors
 * interested in reusing these course materials should contact the
 * author.
 */

#include <stdint.h>
#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include <map>
#include <string>
#include <vector>

#include "./HttpRequest.h"
#include "./HttpUtils.h"
#include "./HttpConnection.h"
#define kBufLength 1024

using std::map;
using std::string;
using std::vector;

namespace hw4 {

static const char* kHeaderEnd = "\r\n\r\n";
static const int kHeaderEndLen = 4;


bool HttpConnection::GetNextRequest(HttpRequest* const request) {
  // Use WrappedRead from HttpUtils.cc to read bytes from the files into
  // private buffer_ variable. Keep reading until:
  // 1. The connection drops
  // 2. You see a "\r\n\r\n" indicating the end of the request header.
  //
  // Hint: Try and read in a large amount of bytes each time you call
  // WrappedRead.
  //
  // After reading complete request header, use ParseRequest() to parse into
  // an HttpRequest and save to the output parameter request.
  //
  // Important note: Clients may send back-to-back requests on the same socket.
  // This means WrappedRead may also end up reading more than one request.
  // Make sure to save anything you read after "\r\n\r\n" in buffer_ for the
  // next time the caller invokes GetNextRequest()!

  // STEP 1:
  // Read the data until we find the end of the request header or the
  // connection drops.
  while (1) {
    // Check if we already have a complete request in the buffer.
    size_t pos = buffer_.find(kHeaderEnd);
    if (pos != string::npos) {
      break;
    }

    // Read more data into the buffer.
    char buf[kBufLength];
    int bytes_read = WrappedRead(fd_, reinterpret_cast<unsigned char *>(buf),
    kBufLength);

    // An error occurred or connection failed.
    if (bytes_read <= 0) {
      return false;
    }

    buffer_.append(buf, bytes_read);
  }

  size_t pos_end = buffer_.find(kHeaderEnd);

  if (pos_end != string::npos) {
    // Parse the request.
    string request_str = buffer_.substr(0, pos_end);
    *request = ParseRequest(request_str);

    // Save remaining data in buffer_ for future requests.
    buffer_ = buffer_.substr(pos_end + kHeaderEndLen);
    return true;
  }

  return false;
}

bool HttpConnection::WriteResponse(const HttpResponse& response) const {
  string str = response.GenerateResponseString();
  int res = WrappedWrite(fd_,
                         reinterpret_cast<const unsigned char*>(str.c_str()),
                         str.length());
  if (res != static_cast<int>(str.length()))
    return false;
  return true;
}

HttpRequest HttpConnection::ParseRequest(const string& request) const {
  HttpRequest req("/");  // by default, get "/".

  // Plan for STEP 2:
  // 1. Split the request into different lines (split on "\r\n").
  // 2. Extract the URI from the first line and store it in req.URI.
  // 3. For the rest of the lines in the request, track the header name and
  //    value and store them in req.headers_ (e.g. HttpRequest::AddHeader).
  //
  // Hint: Take a look at HttpRequest.h for details about the HTTP header
  // format that you need to parse.
  //
  // You'll probably want to look up boost functions for:
  // - Splitting a string into lines on a "\r\n" delimiter
  // - Trimming whitespace from the end of a string
  // - Converting a string to lowercase.
  //
  // Note: If a header is malformed, skip that line.

  // STEP 2:
  // Split the request into different lines.
  vector<string> lines;
  boost::split(lines, request, boost::is_any_of("\r\n"),
  boost::token_compress_on);

  if (lines.empty()) {
    // If there is no lines, return the default request.
    return req;
  }

  // Trim whitespace from each line.
  for (auto& line : lines) {
    boost::trim(line);
  }

  // Parse the request line (the first line of the HTTP request).
  vector<string> request_line_parts;
  boost::split(request_line_parts, lines[0], boost::is_any_of(" "),
  boost::token_compress_on);

  if (request_line_parts.size() >= 2) {
    // The request line should have at least the method and the URI.
    req.set_uri(request_line_parts[1]);
  }

  // Parse the headers
  for (size_t i = 1; i < lines.size(); i++) {
    vector<string> headername;
    boost::split(headername, lines[i], boost::is_any_of(": "),
    boost::token_compress_on);
    boost::algorithm::to_lower(headername[0]);
    req.AddHeader(headername[0], headername[1]);
  }

  return req;
}

}  // namespace hw4
