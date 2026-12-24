/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */
#ifndef _OPENFIGI_ISIN_H
#define _OPENFIGI_ISIN_H


#include <String.h>

#include <openfigi/OpenFigi.h>


namespace OpenFigi {


// An ISIN (ISO 6166): 2 letters of the country, 9 letters or digits, and a
// check digit (Luhn on the digits, a letter counting as two digits:
// A = 10 … Z = 35).

// Without the spaces, in capitals: " fr0000054470 " gives "FR0000054470".
OPENFIGI_EXPORT BString NormalizeIsin(const char* text);
// The form and the check digit; the ISIN must be normalized.
OPENFIGI_EXPORT bool IsValidIsin(const char* isin);


}	// namespace OpenFigi


#endif	// _OPENFIGI_ISIN_H
