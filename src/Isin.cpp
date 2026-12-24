/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */


#include <openfigi/Isin.h>

#include <ctype.h>
#include <string.h>


namespace OpenFigi {


BString
NormalizeIsin(const char* text)
{
	BString isin;
	if (text == nullptr)
		return isin;
	for (const char* c = text; *c != '\0'; c++) {
		if (!isspace((unsigned char)*c))
			isin += (char)toupper((unsigned char)*c);
	}
	return isin;
}


bool
IsValidIsin(const char* isin)
{
	if (isin == nullptr || strlen(isin) != 12)
		return false;
	for (int32 i = 0; i < 12; i++) {
		char c = isin[i];
		bool letter = c >= 'A' && c <= 'Z';
		bool digit = c >= '0' && c <= '9';
		if ((i < 2 && !letter) || (i == 11 && !digit) || (!letter && !digit))
			return false;
	}

	// The digits, a letter giving two: "FR00…" gives "152700…".
	BString digits;
	for (int32 i = 0; i < 12; i++) {
		char c = isin[i];
		if (c >= 'A' && c <= 'Z')
			digits << (int32)(c - 'A' + 10);
		else
			digits += c;
	}

	// Luhn: from the right, every second digit is doubled.
	int32 sum = 0;
	bool doubled = false;
	for (int32 i = digits.Length() - 1; i >= 0; i--) {
		int32 value = digits[i] - '0';
		if (doubled) {
			value *= 2;
			if (value > 9)
				value -= 9;
		}
		sum += value;
		doubled = !doubled;
	}
	return sum % 10 == 0;
}


}	// namespace OpenFigi
