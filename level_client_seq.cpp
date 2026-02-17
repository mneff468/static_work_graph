#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>
#include <chrono>
#include <stdexcept>
#include <curl/curl.h>

#include "rapidjson/error/error.h"
#include "rapidjson/reader.h"
#include <rapidjson/document.h>

using namespace std;

static bool debug = false;
static const string SERVICE_URL = "http://hollywood-graph-crawler.bridgesuncc.org/neighbors/";

// Callback to capture HTTP response into a string
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* output) {
    size_t totalSize = size * nmemb;
    output->append((char*)contents, totalSize);
    return totalSize;
}

// URL-encode node names (spaces, etc.)
static string url_encode(CURL* curl, const string& input) {
    char* out = curl_easy_escape(curl, input.c_str(), (int)input.size());
    if (!out) return input;
    string s(out);
    curl_free(out);
    return s;
}

// Fetch raw JSON from the API for one node
static string fetch_neighbors(CURL* curl, const string& node) {
    string url = SERVICE_URL + url_encode(curl, node);
    string response;

    if (debug) cerr << "Request: " << url << "\n";

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    // timeouts
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

    // user agent
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "User-Agent: C++-Client/1.0");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);

    if (res != CURLE_OK) {
        if (debug) cerr << "CURL error: " << curl_easy_strerror(res) << "\n";
        return "{}";
    }

    return response;
}

// Parse JSON and return neighbors list
static vector<string> get_neighbors(const string& json_str) {
    vector<string> neighbors;
    rapidjson::Document doc;
    doc.Parse(json_str.c_str());

    if (doc.HasParseError()) {
        if (debug) cerr << "JSON parse error\n";
        return neighbors;
    }

    if (doc.HasMember("neighbors") && doc["neighbors"].IsArray()) {
        for (const auto& neighbor : doc["neighbors"].GetArray()) {
            if (neighbor.IsString()) neighbors.push_back(neighbor.GetString());
        }
    }
    return neighbors;
}

// Sequential level-by-level BFS
static vector<vector<string>> bfs_sequential(const string& start, int depth) {
    vector<vector<string>> levels;
    levels.reserve(depth + 1);

    unordered_set<string> visited;
    visited.reserve(1 << 20);

    CURL* curl = curl_easy_init();
    if (!curl) return levels;

    levels.push_back({start});
    visited.insert(start);

    for (int d = 0; d < depth; d++) {
        const auto& cur = levels[d];
        vector<string> next;
        next.reserve(cur.size() * 2);

        for (const string& node : cur) {
            string json_str = fetch_neighbors(curl, node);
            auto neigh = get_neighbors(json_str);

            for (const string& nb : neigh) {
                if (visited.insert(nb).second) {
                    next.push_back(nb);
                }
            }
        }

        levels.push_back(std::move(next));
    }

    curl_easy_cleanup(curl);
    return levels;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " \"node_name\" <depth>\n";
        return 1;
    }

    string start_node = argv[1];
    int depth = 0;

    try {
        depth = stoi(argv[2]);
    } catch (...) {
        cerr << "Error: Depth must be an integer.\n";
        return 1;
    }

    if (depth < 0) {
        cerr << "Error: Depth must be >= 0.\n";
        return 1;
    }

    // Required for curl usage in a program
    curl_global_init(CURL_GLOBAL_ALL);

    const auto start_time = chrono::steady_clock::now();

    auto levels = bfs_sequential(start_node, depth);

    // Output: same style as your current program (nodes then size)
    for (const auto& lvl : levels) {
        for (const auto& node : lvl) cout << "- " << node << "\n";
        cout << lvl.size() << "\n";
    }

    const auto end_time = chrono::steady_clock::now();
    chrono::duration<double> elapsed = end_time - start_time;
    cout << "Time to crawl: " << elapsed.count() << "s\n";

    curl_global_cleanup();
    return 0;
}
