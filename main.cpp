#include <iostream>
#include <unordered_map>
#include <list>
#include <string>
#include <chrono>

using namespace std;

// Struct to hold cache item and its expiration time
struct CacheItem {
    string key;
    string value;
    chrono::steady_clock::time_point expireTime;
};

class LRUCacheWithTTL {
private:
    size_t capacity;
    list<CacheItem> itemList; // Doubly-linked list for LRU tracking
    unordered_map<string, list<CacheItem>::iterator> cacheMap; // Fast lookup

public:
    LRUCacheWithTTL(size_t cap) : capacity(cap) {}

    // Insert or update a key with TTL (in seconds)
    void set(const string& key, const string& value, int ttlSeconds) {
        auto expire = chrono::steady_clock::now() + chrono::seconds(ttlSeconds);

        // If key already exists, update and move to front
        if (cacheMap.find(key) != cacheMap.end()) {
            itemList.erase(cacheMap[key]);
            cacheMap.erase(key);
        }

        // If capacity reached, remove Least Recently Used (LRU) item from back
        if (itemList.size() >= capacity) {
            string lruKey = itemList.back().key;
            cout << "[EVICT] Capacity full! Evicting LRU Key: '" << lruKey << "'\n";
            cacheMap.erase(lruKey);
            itemList.pop_back();
        }

        // Insert new item at the front (Most Recently Used)
        itemList.push_front({key, value, expire});
        cacheMap[key] = itemList.begin();
        cout << "[SET] Key '" << key << "' stored successfully (TTL: " << ttlSeconds << "s)\n";
    }

    // Retrieve value if key exists and is not expired
    bool get(const string& key, string& outValue) {
        auto it = cacheMap.find(key);

        if (it == cacheMap.end()) {
            cout << "[MISS] Key '" << key << "' not found.\n";
            return false;
        }

        // Check for TTL Expiration
        if (chrono::steady_clock::now() > it->second->expireTime) {
            cout << "[EXPIRED] Key '" << key << "' has expired!\n";
            itemList.erase(it->second);
            cacheMap.erase(it);
            return false;
        }

        // Move retrieved item to front (Marked as Recently Used)
        CacheItem item = *(it->second);
        itemList.erase(it->second);
        itemList.push_front(item);
        cacheMap[key] = itemList.begin();

        outValue = item.value;
        cout << "[HIT] Key '" << key << "' retrieved: " << outValue << "\n";
        return true;
    }

    // Print all currently active keys
    void printStatus() {
        cout << "\n--- CURRENT ACTIVE CACHE ITEMS ---\n";
        for (const auto& item : itemList) {
            cout << "  Key: " << item.key << " | Value: " << item.value << "\n";
        }
        cout << "----------------------------------\n";
    }
};

int main() {
    cout << "=========================================\n";
    cout << "  LRU IN-MEMORY CACHE ENGINE WITH TTL    \n";
    cout << "=========================================\n\n";

    // Cache with capacity of 2 items
    LRUCacheWithTTL cache(2);

    string value;

    // 1. Set items
    cache.set("user_1", "Muhammad Umar", 3); // Expires in 3s
    cache.set("user_2", "Ali Hassan", 10);   // Expires in 10s

    cache.printStatus();

    // 2. Fetch user_1
    cache.get("user_1", value);

    // 3. Add user_3 (Evicts user_2 because user_1 was recently accessed)
    cout << "\nAdding user_3 (testing LRU Eviction)...\n";
    cache.set("user_3", "Engine_Data", 10);

    cache.printStatus();

    return 0;
}