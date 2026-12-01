#include "FS.hpp"
#include <iostream>
#include <algorithm>

namespace FS {

	/*
	 * Asterisk matching adapted from Linux lib/glob.c:
	 * https://github.com/torvalds/linux/blob/0a6070839b1ef276d5b05bedfb787743e140fb17/lib/glob.c
	 * The upstream code is dual-licensed (GPL-2.0 OR MIT); this adaptation
	 * uses the MIT option. Copyright belongs to the Linux kernel contributors.
	 *
	 * Permission is hereby granted, free of charge, to any person obtaining a
	 * copy of this software and associated documentation files (the "Software"),
	 * to deal in the Software without restriction, including without limitation
	 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
	 * and/or sell copies of the Software, and to permit persons to whom the
	 * Software is furnished to do so, subject to the following conditions:
	 *
	 * The above copyright notice and this permission notice shall be included in
	 * all copies or substantial portions of the Software.
	 *
	 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
	 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
	 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
	 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
	 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
	 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
	 * DEALINGS IN THE SOFTWARE.
	 */
	bool pmatch(const std::string& text, const std::string& pattern)
	{
		if (pattern == "" && text == "/") return true;
		if (pattern == "*" && !text.empty() && (text[0] == '.' || text[0] == '$'))
			return false;

		std::size_t pat = 0, pos = 0;
		std::size_t back_pat = std::string::npos, back_pos = 0;
		while (pos < text.size()) {
			if (pat < pattern.size() && pattern[pat] == '*') {
				back_pat = ++pat;
				back_pos = pos;
			} else if (pat < pattern.size() && pattern[pat] == text[pos]) {
				++pat;
				++pos;
			} else if (back_pat != std::string::npos) {
				pat = back_pat;
				pos = ++back_pos;
			} else {
				return false;
			}
		}
		while (pat < pattern.size() && pattern[pat] == '*') ++pat;
		return pat == pattern.size();
	}
	// EO pmatch

	// return path without trailing slash
	const std::string Entry::path() const
	{
		// reached the root directory?
		if (this == parent) {
			if (parent->name == "") {
				return "/" + this->name;
			} else if (this->name != ".") {
				return this->name;
			} else {
				return ".";
			}
		}
		// child directory
		else if (parent) {
			// return base plus current
			std::string base(parent->path());
			if (base != "/") base += "/";
			return base + this->name;
		}
		// should not happen?
		else {
			// just the name
			return this->name;
		}
	}

	// helper to compare/sort pointer objects
	static bool comparePtrToNode(Entry* a, Entry* b)
	{
		// may be same object
		if (a == b) return true;
		// move nulls to top
		if (a == NULL) return true;
		if (b == NULL) return false;
		// query if directories
		bool isDirA = a->isDirectory();
		bool isDirB = b->isDirectory();
		// only one directory
		if (isDirA != isDirB) {
			// move directory up
			return b->isDirectory();
		}
		// should move up
		return (*a < *b);
	}

	// main method to get our sub children
	const std::vector<Entry*>& Entry::getEntries()
	{
		// special directory nodes contain the same as parent or grandparent node
		// we should force collapse here to avoid that we read them multiple times
		// need to account for reference matching with how we store the path found
		if (collapse && parent && this != parent) {
			if (name == ".") return parent->getEntries();
			if (name == "..") return parent->parent->getEntries();
		}
		// check if we already loaded the children
		if (this->loaded == true) return this->entries;
		// maybe we already know it is not a directory?
		if (this->directory == false) return this->entries;
		// get the full path to the directory
		std::string path(this->path() + "/");
		// try to open directory handle
		if(DIR *dh = opendir(path.c_str())) {
			// read in all entries from directory
			while (struct dirent* entry = readdir(dh)) {
				if (const char* name = entry->d_name) {
					this->add(std::string(name));
				}
			}
			// release handle
			closedir(dh);
		}
		// directory fail
		// assume wrong type
		else {
			this->directory = false;
		}
		// update status flag
		this->fetched = true;
		this->loaded = true;
		// enfore alphanumeric order
		std::sort(entries.begin(), entries.end(), comparePtrToNode);
			// return entries
		return this->entries;
	}

	// execute search on current node
	void Match::execute(Entry& entry)
	{

		// abort if end level reached
		if (lvl == patterns.size()) {
			if (entry.matched == false) {
				bool dir = entry.isDirectory();
				if (!directory || dir) {
					entry.matched = true;
					matches.push_back(&entry);
				}
			}
			return;
		}

		// get pattern part for current level
		const std::string& pattern = patterns.at(lvl);

		// special case when ending with empty pattern
		// we should only match directories (the parent)
		if (pattern.empty() && lvl + 1 == patterns.size())
		{
			this->lvl += 1;
			if (entry.parent != NULL)
			{ this->execute(*entry.parent); }
			else { this->execute(entry); }
			this->lvl -= 1;
		}
		// dispatch starglob matching
		else if (pattern == "**") {
			this->lvl += 1;
			this->recursive(entry);
			this->lvl -= 1;
		}
		// match this entry name
		else if (pmatch(entry.name, pattern)) {
			// test if we exhausted patterns
			// means we must not go any deeper
			if (lvl + 1 == patterns.size()) {
				if (entry.matched == false) {
					entry.matched = true;
					matches.push_back(&entry);
				}
			}
			// should we filter directories
			else if (patterns.at(lvl + 1).empty()) {
				if (entry.matched == false) {
					entry.matched = true;
					if (entry.isDirectory())
						matches.push_back(&entry);
				}
			}
			// check next partial pattern
			else {
				// get iterators for child entries
				const std::vector<Entry*>& entries = entry.getEntries();
				std::vector<Entry*>::const_iterator it = entries.begin();
				std::vector<Entry*>::const_iterator end = entries.end();
				this->lvl += 1;
				while (it != end) {
					Entry* child = *it;
					this->execute(*child);
					it += 1;
				}
				this->lvl -= 1;
			}
		}
	}
	// EO execute

	// match recursively on children
	void Match::recursive(Entry& entry)
	{
		if (lvl == patterns.size()) {
			// do not visit certain nodes
			if (entry.name == ".") return;
			if (entry.name == "..") return;
			if (entry.name[0] == '.') return;
			if (entry.name[0] == '$') return;
		}
		// apply on ourself
		this->execute(entry);
		// do not visit certain nodes
		if (entry.name == ".") return;
		if (entry.name == "..") return;
		if (entry.name[0] == '.') return;
		if (entry.name[0] == '$') return;
		// get iterators for entries and apply recursive
		const std::vector<FS::Entry*>& entries = entry.getEntries();
		std::vector<FS::Entry*>::const_iterator it = entries.begin();
		std::vector<FS::Entry*>::const_iterator end = entries.end();
		while (it != end) {
			FS::Entry* child = *it;
			this->recursive(*child);
			it += 1;
		}
	}
	// EO recursive

}
