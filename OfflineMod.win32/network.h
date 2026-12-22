/**
* @file network.h
* @author Arves100
* @date 26/11/2026
* @brief Synchronous HTTP client helpers (libcurl)
*/
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <string>

/**
* HTTP verb used by a request.
*/
enum class NetworkMethod
{
	Get,
	Post,
};

/**
* Value of the Content-Type header sent with the request body.
*/
enum class NetworkContentType
{
	None,   //!< No Content-Type header is sent
	Text,   //!< text/plain
	Json,   //!< application/json
};

/**
* Parameters for a single synchronous HTTP request.
*/
struct NetworkRequest
{
	const char* host;                  //!< Host name or IP to connect to
	uint16_t port;                     //!< TCP port
	NetworkMethod method;              //!< HTTP verb
	const char* path;                  //!< Request path ("/foo/bar")
	NetworkContentType content_type;   //!< Content-Type of the request body
	std::string body;                  //!< Request body (sent only with NetworkMethod::Post)
	uint32_t timeout_ms;               //!< Connect / send / receive timeout
	size_t max_response_bytes;         //!< Upper bound on the bytes read from the body (0 = unlimited)
	bool use_https;                    //!< Use https:// instead of http://
	bool bypass_certificate;           //!< When use_https is set, skip peer and host certificate verification

	NetworkRequest() : host("127.0.0.1"),
		port(80),
		method(NetworkMethod::Get),
		path("/"),
		content_type(NetworkContentType::None),
		timeout_ms(1000),
		max_response_bytes(0),
		use_https(false),
		bypass_certificate(false)
	{
	}
};

/**
* Performs a blocking HTTP request and reads the response body.
* @param req Request parameters
* @param response Receives the response body (cleared first)
* @return true if the request was sent and a non-empty body was read, false otherwise
*/
extern bool network_request(const NetworkRequest& req, std::string& response);
