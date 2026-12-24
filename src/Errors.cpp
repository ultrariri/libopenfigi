/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */


#include <openfigi/OpenFigi.h>

#include <string.h>


namespace OpenFigi {


const char*
ErrorString(status_t status)
{
	switch (status) {
		case kErrorInvalidKey:
			return "OpenFIGI refused the API key";
		case kErrorRateLimited:
			return "Too many requests to OpenFIGI";
		case kErrorTooManyJobs:
			return "Too many mapping jobs in one request";
		case kErrorHttp:
			return "OpenFIGI answered with an HTTP error";
		case kErrorUnreachable:
			return "OpenFIGI could not be reached";
		case B_BAD_DATA:
			return "The answer of OpenFIGI could not be read";
		case B_ENTRY_NOT_FOUND:
			return "No security found";
		default:
			return strerror(status);
	}
}


}	// namespace OpenFigi
