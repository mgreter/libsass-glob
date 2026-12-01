#include "../vendor/FS.hpp"

#include <iostream>
#include <string>

int main()
{
	struct Case {
		const char* text;
		const char* pattern;
		bool expected;
	};
	const Case cases[] = {
		{"", "", true},
		{"/", "", true},
		{"", "*", true},
		{".", "*", false},
		{"..", "*", false},
		{".hidden", "*", false},
		{"$private", "*", false},
		{".hidden", ".*", true},
		{"$private", "$*", true},
		{"alpha.scss", "*.scss", true},
		{"alpha.css", "*.scss", false},
		{"aaab", "*aab", true},
		{"aaaab", "a*aab", true},
		{"aabaabaab", "a*baab", true},
		{"abc", "a**c", true},
		{"ab", "a*b*c", false},
		{"abc", "a?c", false},
		{"a?c", "a?c", true},
		{"abc", "a[ab]c", false},
		{"a[ab]c", "a[ab]c", true},
		{"a*bc", "a*bc", true},
	};
	for (const Case& test : cases) {
		if (FS::pmatch(test.text, test.pattern) != test.expected) {
			std::cerr << "Unexpected match: text=" << test.text
			          << " pattern=" << test.pattern << '\n';
			return 1;
		}
	}

	const std::string with_nul("a\0b", 3);
	if (!FS::pmatch(with_nul, "a*b") || FS::pmatch(with_nul, "ab"))
		return 1;
}
