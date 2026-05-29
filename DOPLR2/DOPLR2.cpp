#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cctype>

using namespace std;

struct TestCase {
	vector<pair<int, int>> wallet;
	int amount;
	string strategy;
};

struct Result {
	vector<pair<int, int>> dispense;
};



class Parser {
private:
	string s;
	int pos = 0;

	void skipSpaces() {
		while (pos < (int)s.size() && isspace(s[pos])) {
			pos++;
		}
	}

	void expect(char c) {
		skipSpaces();

		if (s[pos] != c) {
			cerr << "JSON parse error\n";
			exit(1);
		}

		pos++;
	}

	string parseString() {
		skipSpaces();

		expect('"');

		string res;

		while (s[pos] != '"') {
			res += s[pos];
			pos++;
		}

		expect('"');

		return res;
	}

	int parseInt() {
		skipSpaces();

		int val = 0;

		while (isdigit(s[pos])) {
			val = val * 10 + (s[pos] - '0');
			pos++;
		}

		return val;
	}

	vector<pair<int, int>> parseWallet() {
		vector<pair<int, int>> wallet;

		expect('[');

		skipSpaces();

		while (s[pos] != ']') {

			expect('[');

			int nominal = parseInt();

			expect(',');

			int count = parseInt();

			expect(']');

			wallet.push_back({ nominal, count });

			skipSpaces();

			if (s[pos] == ',') {
				pos++;
			}
		}

		expect(']');

		return wallet;
	}

public:
	Parser(const string& str) : s(str) {}

	vector<TestCase> parse() {

		vector<TestCase> tests;

		expect('[');

		skipSpaces();

		while (s[pos] != ']') {

			TestCase tc;

			expect('{');

			while (true) {

				string key = parseString();

				expect(':');

				if (key == "wallet") {
					tc.wallet = parseWallet();
				}
				else if (key == "amount") {
					tc.amount = parseInt();
				}
				else if (key == "strategy") {
					tc.strategy = parseString();
				}

				skipSpaces();

				if (s[pos] == ',') {
					pos++;
					continue;
				}

				if (s[pos] == '}') {
					break;
				}
			}

			expect('}');

			tests.push_back(tc);

			skipSpaces();

			if (s[pos] == ',') {
				pos++;
			}
		}

		expect(']');

		return tests;
	}
};



class Solver {
private:

	vector<pair<int, int>> wallet;

	vector<int> current;
	vector<int> best;

	int amount;
	string strategy;

	bool found = false;



	bool betterMAX(const vector<int>& a,
		const vector<int>& b) {

		for (int i = 0; i < (int)a.size(); i++) {

			if (a[i] != b[i]) {
				return a[i] > b[i];
			}
		}

		return false;
	}


	bool betterMIN(const vector<int>& a,
		const vector<int>& b) {

		for (int i = 0; i < (int)a.size(); i++) {

			if (a[i] != b[i]) {
				return a[i] > b[i];
			}
		}

		return false;
	}



	int getDiff(const vector<int>& v) {

		int mn = 1e9;
		int mx = -1e9;

		for (int x : v) {
			mn = min(mn, x);
			mx = max(mx, x);
		}

		return mx - mn;
	}

	int getMaxCount(const vector<int>& v) {

		int mx = 0;

		for (int x : v) {
			mx = max(mx, x);
		}

		return mx;
	}

	bool betterUNIFORM(const vector<int>& a,
		const vector<int>& b) {

		int da = getDiff(a);
		int db = getDiff(b);

		if (da != db) {
			return da < db;
		}

		int ma = getMaxCount(a);
		int mb = getMaxCount(b);

		if (ma != mb) {
			return ma < mb;
		}

		for (int i = 0; i < (int)a.size(); i++) {

			if (a[i] != b[i]) {
				return a[i] > b[i];
			}
		}

		return false;
	}

	///////

	bool better(const vector<int>& a,
		const vector<int>& b) {

		if (!found) {
			return true;
		}

		if (strategy == "MAX") {
			return betterMAX(a, b);
		}

		if (strategy == "MIN") {
			return betterMIN(a, b);
		}

		return betterUNIFORM(a, b);
	}

	///////

	void dfs(int idx, int remain) {

		if (remain == 0) {

			if (better(current, best)) {
				best = current;
				found = true;
			}

			return;
		}

		if (idx == (int)wallet.size()) {
			return;
		}

		int nominal = wallet[idx].first;
		int limit = wallet[idx].second;

		int maxTake = min(limit, remain / nominal);

		for (int take = maxTake; take >= 0; take--) {

			current[idx] = take;

			dfs(idx + 1,
				remain - take * nominal);

			current[idx] = 0;
		}
	}

public:

	Result solve(TestCase tc) {

		wallet = tc.wallet;
		amount = tc.amount;
		strategy = tc.strategy;

		if (strategy == "MAX") {

			sort(wallet.begin(),
				wallet.end(),
				[](const auto& a, const auto& b) {
					return a.first > b.first;
				});
		}
		else {

			sort(wallet.begin(),
				wallet.end(),
				[](const auto& a, const auto& b) {
					return a.first < b.first;
				});
		}

		current.assign(wallet.size(), 0);
		best.assign(wallet.size(), 0);

		found = false;

		dfs(0, amount);

		Result res;

		if (!found) {
			return res;
		}

		for (int i = 0; i < (int)wallet.size(); i++) {

			if (best[i] > 0) {

				res.dispense.push_back({
				wallet[i].first,
				best[i]
					});
			}
		}

		return res;
	}
};


void writeOutput(const vector<Result>& results) {

	ofstream fout("output.json");

	fout << "[\n";

	for (int i = 0; i < (int)results.size(); i++) {

		fout << " {\n";
		fout << " \"dispense\": [";

		auto& d = results[i].dispense;

		if (!d.empty()) {
			fout << "\n";
		}

		for (int j = 0; j < (int)d.size(); j++) {

			fout << " ["
				<< d[j].first
				<< ", "
				<< d[j].second
				<< "]";

			if (j + 1 != (int)d.size()) {
				fout << ",";
			}

			fout << "\n";
		}

		if (!d.empty()) {
			fout << " ";
		}

		fout << "]\n";

		fout << " }";

		if (i + 1 != (int)results.size()) {
			fout << ",";
		}

		fout << "\n";
	}

	fout << "]\n";
}


int main() {

	ifstream fin("input.json");

	if (!fin.is_open()) {

		cerr << "Cannot open input.json\n";
		return 1;
	}

	string json(
		(istreambuf_iterator<char>(fin)),
		istreambuf_iterator<char>()
	);

	Parser parser(json);

	vector<TestCase> tests = parser.parse();

	Solver solver;

	vector<Result> results;

	for (auto& tc : tests) {
		results.push_back(
			solver.solve(tc)
		);
	}

	writeOutput(results);

	return 0;
}