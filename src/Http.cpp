/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */


// The requests to OpenFIGI, with BHttpSession of Haiku (netservices2,
// private API in the static libnetservices2.a).


#include "Private.h"

#include <memory>
#include <new>
#include <stdlib.h>
#include <string>
#include <string_view>

#include <DataIO.h>
#include <ErrorsExt.h>
#include <HttpFields.h>
#include <HttpRequest.h>
#include <HttpResult.h>
#include <HttpSession.h>
#include <Json.h>
#include <Url.h>


using namespace BPrivate::Network;


namespace OpenFigi {


static const char* kBaseUrl = "https://api.openfigi.com";


// HAIKU-BUG-0004 (Haiku R1/beta6): destroying a BHttpSession just after a
// request may free memory twice (crash) or wait for ever, and destroying
// it at the end of the program throws. One session, created at the first
// request and never destroyed, serves every request of the program: it is
// meant to be shared between threads.
static BHttpSession&
Session()
{
	// Thread-safe initialization; tried again if the constructor throws.
	static BHttpSession* session = new BHttpSession();
	return *session;
}


static int32
RetryAfter(const BHttpResult& result)
{
	const BHttpFields& fields = result.Fields();
	auto field = fields.FindField("retry-after");
	if (field == fields.end())
		return 0;
	// Seconds; the HTTP date form is not used by OpenFIGI.
	std::string value(field->Value());
	int32 seconds = atoi(value.c_str());
	return seconds > 0 ? seconds : 0;
}


static status_t
StatusOf(int16 code)
{
	switch (code) {
		case 200:
			return B_OK;
		case 401:
			return kErrorInvalidKey;
		case 413:
			return kErrorTooManyJobs;
		case 429:
			return kErrorRateLimited;
		default:
			return kErrorHttp;
	}
}


// The text of an error answer: OpenFIGI sends either plain text or
// {"error": "…"}.
static BString
ErrorText(const BString& body)
{
	BMessage json;
	const char* text;
	if (BPrivate::BJson::Parse(body, json) == B_OK
		&& json.FindString("error", &text) == B_OK)
		return BString(text);
	BString trimmed(body);
	trimmed.Trim();
	return trimmed;
}


status_t
Request(const char* path, const BString* body, const BString& apiKey,
	bigtime_t timeout, BMessage& json, ErrorDetails* details)
{
	SetDetails(details, 0, 0, nullptr);
	BString url(kBaseUrl);
	url << path;

	BString text;
	try {
		BHttpRequest request(BUrl(url.String(), true));
		request.SetTimeout(timeout);
		if (!apiKey.IsEmpty()) {
			BHttpFields fields;
			fields.AddField("X-OPENFIGI-APIKEY",
				std::string_view(apiKey.String(), apiKey.Length()));
			request.SetFields(fields);
		}
		if (body != nullptr) {
			request.SetMethod(BHttpMethod::Post);
			std::unique_ptr<BMallocIO> input(new BMallocIO());
			if (input->Write(body->String(), body->Length()) != body->Length())
				return B_NO_MEMORY;
			input->Seek(0, SEEK_SET);
			request.SetRequestBody(std::move(input), "application/json",
				body->Length());
		}

		BHttpResult result = Session().Execute(std::move(request));
		int16 code = result.Status().code;
		const BHttpBody& resultBody = result.Body();
		if (resultBody.text)
			text = *resultBody.text;

		status_t status = StatusOf(code);
		if (status != B_OK) {
			SetDetails(details, code,
				status == kErrorRateLimited ? RetryAfter(result) : 0,
				ErrorText(text).String());
			return status;
		}
		SetDetails(details, code, 0, nullptr);
	} catch (const std::bad_alloc&) {
		return B_NO_MEMORY;
	} catch (const BError& error) {
		SetDetails(details, 0, 0, error.DebugMessage().String());
		return kErrorUnreachable;
	} catch (const std::exception& error) {
		SetDetails(details, 0, 0, error.what());
		return kErrorUnreachable;
	}

	if (text.IsEmpty() || BPrivate::BJson::Parse(text, json) != B_OK)
		return B_BAD_DATA;
	return B_OK;
}


}	// namespace OpenFigi
