#include "../vendor/FS.hpp"

#include <iostream>
#include <string>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <fnmatch.h>

static std::vector<std::string> strings(const char* alphabet, int max_length)
{
	std::vector<std::string> all(1);
	std::vector<std::string> level(1);
	for (int length = 0; length < max_length; ++length) {
		std::vector<std::string> next;
		for (const std::string& prefix : level)
			for (const char* c = alphabet; *c; ++c)
				next.push_back(prefix + *c);
		all.insert(all.end(), next.begin(), next.end());
		level.swap(next);
	}
	return all;
}
#endif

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

#if defined(__unix__) || defined(__APPLE__)
	const std::vector<std::string> texts = strings("ab.$*", 4);
	const std::vector<std::string> patterns = strings("ab*", 4);
	for (const std::string& pattern : patterns) {
		for (const std::string& text : texts) {
			bool expected = fnmatch(pattern.c_str(), text.c_str(), FNM_NOESCAPE) == 0;
			if (pattern == "*" && !text.empty() && (text[0] == '.' || text[0] == '$'))
				expected = false;
			if (FS::pmatch(text, pattern) != expected) {
				std::cerr << "Reference mismatch: text=" << text
				          << " pattern=" << pattern << '\n';
				return 1;
			}
		}
	}
#endif
}
