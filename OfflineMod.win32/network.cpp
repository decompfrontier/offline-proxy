/**
* @file network.cpp
* @author Arves100
* @date 26/11/2026
* @brief Synchronous HTTP client helpers (libcurl)
*/
#include "pch.h"
#include "network.h"

#include <curl/curl.h>

namespace {

struct WriteContext
{
	explicit WriteContext(std::string& response, size_t max_bytes) :
		response(response),
		max_bytes(max_bytes),
		truncated(false)
	{
	}

	std::string& response;
	size_t max_bytes; // 0 = unlimited
	bool truncated;
};

static size_t write_callback(char* ptr, size_t size, size_t nmemb, void* userdata)
{
	WriteContext* ctx = (WriteContext*)userdata;
	const size_t total = size * nmemb;
	size_t take = total;

	if (ctx->max_bytes != 0)
	{
		const size_t left = ctx->max_bytes - ctx->response.size();
		if (take > left)
		{
			take = left;
			ctx->truncated = true;
		}
	}

	ctx->response.append(ptr, take);

	// Returning less than `total` makes libcurl abort the transfer with
	// CURLE_WRITE_ERROR, which is what we want once the limit is hit.
	return ctx->truncated ? take : total;
}

static const char* content_type_header(NetworkContentType type)
{
	switch (type)
	{
	case NetworkContentType::Text:
		return "Content-Type: text/plain";
	case NetworkContentType::Json:
		return "Content-Type: application/json";
	case NetworkContentType::None:
	default:
		return nullptr;
	}
}

} // namespace

bool network_request(const NetworkRequest& req, std::string& response)
{
	response.clear();

	CURL* curl = curl_easy_init();
	if (!curl)
		return false;

	std::string url;
	url.append(req.use_https ? "https://" : "http://");
	url.append(req.host);
	url.append(":");
	url.append(std::to_string(req.port));
	url.append(req.path);

	WriteContext ctx(response, req.max_response_bytes);

	const long timeout = (long)req.timeout_ms;

	curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
	curl_easy_setopt(curl, CURLOPT_USERAGENT, USER_AGENT);
	curl_easy_setopt(curl, CURLOPT_NOPROXY, "*");        // direct connection, like INTERNET_OPEN_TYPE_DIRECT
	curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);        // required for timeouts in multithreaded hosts
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, timeout);
	curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, timeout);
	curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);     // treat HTTP >= 400 as failure
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &ctx);

	switch (req.method)
	{
	case NetworkMethod::Post:
		curl_easy_setopt(curl, CURLOPT_POST, 1L);
		curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)req.body.size());
		curl_easy_setopt(curl, CURLOPT_POSTFIELDS, req.body.c_str());
		break;
	case NetworkMethod::Get:
	default:
		curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
		break;
	}

	struct curl_slist* headers = nullptr;
	const char* contentType = content_type_header(req.content_type);
	if (contentType)
	{
		headers = curl_slist_append(headers, contentType);
		curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
	}

	if (req.use_https && req.bypass_certificate)
	{
		curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
		curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
	}

	CURLcode res = curl_easy_perform(curl);
	curl_easy_cleanup(curl);
	curl_slist_free_all(headers);

	// A write error caused by our own size limit is not a failure.
	const bool ok = (res == CURLE_OK) || (res == CURLE_WRITE_ERROR && ctx.truncated);
	if (!ok)
	{
		response.clear();
		return false;
	}

	return !response.empty();
}
