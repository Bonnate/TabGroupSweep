#include "engine.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <leveldb/db.h>
#include <leveldb/write_batch.h>
#include <map>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
// clang-format off
#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <tlhelp32.h>
// clang-format on
#else
#include <CommonCrypto/CommonDigest.h>
#include <fcntl.h>
#include <libproc.h>
#include <sys/sysctl.h>
#include <unistd.h>
#endif

namespace sweep {
using J = nlohmann::json;
namespace fs = std::filesystem;
using Bytes = std::string;
using Rows = std::map<Bytes, Bytes>;
const std::string DATA = "saved_tab_group-dt-", META = "saved_tab_group-md-",
                  PREFIX = "saved_tab_group-";
struct Error : std::runtime_error {
  using std::runtime_error::runtime_error;
};
void need(bool condition, const char *error) {
  if (!condition)
    throw Error(error);
}
uint64_t now() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}
fs::path path(const std::string &s) { return fs::u8path(s); }
std::string utf(const fs::path &p) { return p.u8string(); }
std::string file(const fs::path &p) {
  std::ifstream in(p, std::ios::binary);
  need(in.good(), "read_failed");
  return {(std::istreambuf_iterator<char>(in)), {}};
}
bool starts(const std::string &a, const std::string &b) {
  return a.compare(0, b.size(), b) == 0;
}
std::string hash(const std::string &value, bool sha1 = false) {
#ifdef _WIN32
  BCRYPT_ALG_HANDLE alg = nullptr;
  BCRYPT_HASH_HANDLE h = nullptr;
  need(BCryptOpenAlgorithmProvider(
           &alg, sha1 ? BCRYPT_SHA1_ALGORITHM : BCRYPT_SHA256_ALGORITHM,
           nullptr, 0) >= 0,
       "hash_failed");
  ULONG len = 0, n = 0;
  BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&len, sizeof(len), &n,
                    0);
  std::vector<unsigned char> state(len);
  std::string out(sha1 ? 20 : 32, '\0');
  auto status = BCryptCreateHash(alg, &h, state.data(), len, nullptr, 0, 0);
  if (status >= 0)
    status = BCryptHashData(h, (PUCHAR)value.data(), (ULONG)value.size(), 0);
  if (status >= 0)
    status = BCryptFinishHash(h, (PUCHAR)out.data(), (ULONG)out.size(), 0);
  if (h)
    BCryptDestroyHash(h);
  BCryptCloseAlgorithmProvider(alg, 0);
  need(status >= 0, "hash_failed");
  return out;
#else
  std::string out(sha1 ? CC_SHA1_DIGEST_LENGTH : CC_SHA256_DIGEST_LENGTH, '\0');
  if (sha1)
    CC_SHA1(value.data(), (CC_LONG)value.size(), (unsigned char *)out.data());
  else
    CC_SHA256(value.data(), (CC_LONG)value.size(), (unsigned char *)out.data());
  return out;
#endif
}
std::string hex(const Bytes &s) {
  const char *h = "0123456789abcdef";
  std::string out;
  for (unsigned char c : s) {
    out += h[c >> 4];
    out += h[c & 15];
  }
  return out;
}
Bytes unhex(const std::string &s) {
  need(s.size() % 2 == 0 && s.size() < 64 * 1024 * 1024, "invalid_backup");
  Bytes out;
  for (size_t i = 0; i < s.size(); i += 2) {
    auto d = [](char c) {
      if (c >= '0' && c <= '9')
        return c - '0';
      if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
      throw Error("invalid_backup");
    };
    out.push_back(char((d(s[i]) << 4) | d(s[i + 1])));
  }
  return out;
}
std::string b64(const Bytes &in) {
  const char *chars =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  unsigned v = 0;
  int bits = -6;
  for (unsigned char c : in) {
    v = (v << 8) | c;
    bits += 8;
    while (bits >= 0) {
      out += chars[(v >> bits) & 63];
      bits -= 6;
    }
  }
  if (bits > -6)
    out += chars[((v << 8) >> (bits + 8)) & 63];
  while (out.size() % 4)
    out += '=';
  return out;
}
bool uuid(const std::string &s) {
  static const std::regex re(
      "[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}");
  return std::regex_match(s, re);
}

// Preserve unrecognized protobuf fields verbatim. Singular fields we depend
// on must occur once with the expected wire type; malformed data is refused.
struct Field {
  unsigned id, wire;
  uint64_t number = 0;
  Bytes bytes, raw;
};
uint64_t var(const Bytes &s, size_t &p) {
  uint64_t n = 0;
  for (unsigned i = 0; i < 10; i++) {
    need(p < s.size(), "unsupported_record");
    unsigned char b = s[p++];
    need(i < 9 || b < 2, "unsupported_record");
    n |= uint64_t(b & 127) << (i * 7);
    if (!(b & 128))
      return n;
  }
  throw Error("unsupported_record");
}
Bytes var(uint64_t n) {
  Bytes out;
  do {
    out += char((n & 127) | (n > 127 ? 128 : 0));
    n >>= 7;
  } while (n);
  return out;
}
Bytes scalar(unsigned f, uint64_t n) { return var(uint64_t(f) * 8) + var(n); }
Bytes blob(unsigned f, const Bytes &b) {
  return var(uint64_t(f) * 8 + 2) + var(b.size()) + b;
}
struct Proto {
  std::vector<Field> fields;
  explicit Proto(const Bytes &s) {
    size_t p = 0;
    while (p < s.size()) {
      size_t start = p;
      auto tag = var(s, p);
      need((tag >> 3) > 0 && (tag >> 3) < (1u << 29), "unsupported_record");
      Field f{unsigned(tag >> 3), unsigned(tag & 7)};
      if (f.wire == 0)
        f.number = var(s, p);
      else if (f.wire == 2) {
        auto n = var(s, p);
        need(n <= s.size() - p, "unsupported_record");
        f.bytes = s.substr(p, size_t(n));
        p += size_t(n);
      } else if (f.wire == 1 || f.wire == 5) {
        size_t n = f.wire == 1 ? 8 : 4;
        need(n <= s.size() - p, "unsupported_record");
        p += n;
      } else
        throw Error("unsupported_record");
      f.raw = s.substr(start, p - start);
      fields.push_back(std::move(f));
    }
  }
  const Field *get(unsigned id, unsigned wire) const {
    const Field *r = nullptr;
    for (const auto &f : fields)
      if (f.id == id) {
        need(r == nullptr && f.wire == wire, "unsupported_record");
        r = &f;
      }
    return r;
  }
  Bytes str(unsigned id) const {
    auto f = get(id, 2);
    return f ? f->bytes : Bytes();
  }
  uint64_t num(unsigned id, uint64_t fallback = 0) const {
    auto f = get(id, 0);
    return f ? f->number : fallback;
  }
  void erase(unsigned id) {
    fields.erase(std::remove_if(fields.begin(), fields.end(),
                                [&](auto &f) { return f.id == id; }),
                 fields.end());
  }
  void set(unsigned id, uint64_t n) {
    erase(id);
    fields.push_back({id, 0, n, {}, scalar(id, n)});
  }
  void set(unsigned id, const Bytes &b) {
    erase(id);
    fields.push_back({id, 2, 0, b, blob(id, b)});
  }
  Bytes encode() const {
    auto copy = fields;
    std::stable_sort(copy.begin(), copy.end(),
                     [](auto &a, auto &b) { return a.id < b.id; });
    Bytes out;
    for (auto &f : copy)
      out += f.raw;
    return out;
  }
};
struct Entity {
  std::string guid, title, parent;
  bool group = false, protectedGroup = false;
  uint64_t color = 0, position = 0;
  Bytes specifics;
};
Entity parse(const std::string &key, const Bytes &raw) {
  Proto wrap(raw);
  auto version = wrap.get(1, 0);
  need(!version || version->number == 1, "unsupported_schema");
  auto payload = wrap.str(2);
  need(!payload.empty(), "unsupported_record");
  Proto spec(payload);
  Entity e;
  e.specifics = payload;
  e.guid = spec.str(1);
  need(uuid(e.guid) && key == DATA + e.guid, "invalid_entity_identity");
  auto g = spec.get(4, 2), t = spec.get(5, 2);
  need(bool(g) != bool(t), "unsupported_record");
  if (g) {
    Proto group(g->bytes);
    e.group = true;
    e.title = group.str(2);
    e.color = group.num(3);
    e.position = group.num(4);
    if (auto local = wrap.get(3, 2)) {
      Proto l(local->bytes);
      e.protectedGroup =
          !l.str(1).empty() || l.num(7) != 0 || !l.str(6).empty();
    }
  } else {
    Proto tab(t->bytes);
    e.parent = tab.str(1);
    need(uuid(e.parent), "invalid_entity_identity");
    e.position = tab.num(2);
  }
  return e;
}
struct Contents {
  std::map<std::string, Entity> groups, tabs;
};
Contents contents(const Rows &rows) {
  Contents out;
  for (auto &[key, value] : rows)
    if (starts(key, DATA)) {
      auto e = parse(key, value);
      (e.group ? out.groups : out.tabs).emplace(e.guid, std::move(e));
    }
  return out;
}
Bytes digest(const Rows &r) {
  Bytes all;
  for (const auto &[k, v] : r) {
    all += var(k.size()) + k + var(v.size()) + v;
  }
  return hex(hash(all));
}

bool targetsRoot(const std::vector<std::string> &arguments,
                 const fs::path &root) {
  // A separately launched automation browser has its own LevelDB lock and
  // must neither block nor be closed by this app. Missing/ambiguous switches
  // conservatively count as the normal Chrome instance.
  std::string suppliedPath;
  bool found = false;
  for (size_t i = 0; i < arguments.size(); i++) {
    const auto &a = arguments[i];
    if (starts(a, "--user-data-dir=")) {
      if (found)
        return true;
      found = true;
      suppliedPath = a.substr(16);
    } else if (a == "--user-data-dir") {
      if (found || i + 1 >= arguments.size())
        return true;
      found = true;
      suppliedPath = arguments[++i];
    }
  }
  if (!found)
    return true;
  auto supplied = path(suppliedPath);
  if (!supplied.is_absolute())
    return true;
  std::error_code ec;
  auto a = fs::weakly_canonical(supplied, ec);
  if (ec)
    return true;
  auto b = fs::weakly_canonical(root, ec);
  if (ec)
    return true;
  auto av = utf(a), bv = utf(b);
#ifdef _WIN32
  std::transform(av.begin(), av.end(), av.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  std::transform(bv.begin(), bv.end(), bv.begin(),
                 [](unsigned char c) { return std::tolower(c); });
#endif
  return av == bv;
}
std::vector<unsigned long> chromePids(const fs::path &root) {
  std::vector<unsigned long> result;
#ifdef _WIN32
  // ProcessCommandLineInformation is a read-only Windows query. If access is
  // denied, retain the process in the result rather than guess it is safe.
  using Query = LONG(WINAPI *)(HANDLE, ULONG, void *, ULONG, ULONG *);
  auto query = (Query)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),
                                     "NtQueryInformationProcess");
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  need(snap != INVALID_HANDLE_VALUE, "process_check_failed");
  PROCESSENTRY32W e{};
  e.dwSize = sizeof(e);
  if (Process32FirstW(snap, &e)) {
    do {
      if (_wcsicmp(e.szExeFile, L"chrome.exe") != 0)
        continue;
      HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE,
                                   e.th32ProcessID);
      std::vector<std::string> arguments;
      bool known = false;
      if (process && query) {
        ULONG size = 0;
        query(process, 60, nullptr, 0, &size);
        if (size > 0 && size < 1024 * 1024) {
          std::vector<unsigned char> bytes(size);
          if (query(process, 60, bytes.data(), size, &size) >= 0) {
            struct Unicode {
              USHORT length, maximum;
              PWSTR buffer;
            };
            auto u = (Unicode *)bytes.data();
            auto begin = (uintptr_t)bytes.data(), end = begin + bytes.size(),
                 p = (uintptr_t)u->buffer;
            if (p >= begin && p <= end && u->length <= end - p &&
                u->length % 2 == 0) {
              std::wstring command(u->buffer, u->length / 2);
              int count = 0;
              auto argv = CommandLineToArgvW(command.c_str(), &count);
              if (argv) {
                for (int i = 0; i < count; i++) {
                  int length = WideCharToMultiByte(
                      CP_UTF8, 0, argv[i], -1, nullptr, 0, nullptr, nullptr);
                  std::string value(length, '\0');
                  WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, value.data(),
                                      length, nullptr, nullptr);
                  value.pop_back();
                  arguments.push_back(value);
                }
                LocalFree(argv);
                known = true;
              }
            }
          }
        }
      }
      if (process)
        CloseHandle(process);
      // Child processes omit the profile switch. Their parent owns the lock;
      // DB::Open remains the independent guard against any shutdown race.
      if (known &&
          std::any_of(arguments.begin(), arguments.end(),
                      [](const auto &a) { return starts(a, "--type="); }))
        continue;
      if (!known || targetsRoot(arguments, root))
        result.push_back(e.th32ProcessID);
    } while (Process32NextW(snap, &e));
  }
  CloseHandle(snap);
#else
  int count = proc_listallpids(nullptr, 0);
  need(count > 0, "process_check_failed");
  std::vector<pid_t> pids(count + 128);
  count = proc_listallpids(pids.data(), int(pids.size() * sizeof(pid_t)));
  need(count >= 0, "process_check_failed");
  for (int i = 0; i < count; i++) {
    char exe[PROC_PIDPATHINFO_MAXSIZE]{};
    if (proc_pidpath(pids[i], exe, sizeof(exe)) <= 0 ||
        std::string(exe).find("/Contents/MacOS/Google Chrome") ==
            std::string::npos)
      continue;
    int mib[] = {CTL_KERN, KERN_PROCARGS2, pids[i]};
    size_t size = 0;
    std::vector<std::string> arguments;
    bool known = false;
    if (sysctl(mib, 3, nullptr, &size, nullptr, 0) == 0 && size > sizeof(int) &&
        size < 4 * 1024 * 1024) {
      std::vector<char> bytes(size);
      if (sysctl(mib, 3, bytes.data(), &size, nullptr, 0) == 0) {
        int argc = 0;
        std::memcpy(&argc, bytes.data(), sizeof(argc));
        size_t p = sizeof(argc);
        while (p < size && bytes[p])
          p++;
        while (p < size && !bytes[p])
          p++;
        for (int a = 0; a < argc && p < size; a++) {
          size_t start = p;
          while (p < size && bytes[p])
            p++;
          if (p == size)
            break;
          arguments.emplace_back(bytes.data() + start, p - start);
          p++;
        }
        known = argc > 0 && arguments.size() == size_t(argc);
      }
    }
    if (!known || targetsRoot(arguments, root))
      result.push_back(pids[i]);
  }
#endif
  return result;
}
bool chromeRunning(const fs::path &root) { return !chromePids(root).empty(); }
void closed(const fs::path &root) {
  need(!chromeRunning(root), "chrome_running");
}
bool linked(const fs::path &p) {
#ifdef _WIN32
  auto attributes = GetFileAttributesW(p.c_str());
  need(attributes != INVALID_FILE_ATTRIBUTES, "read_failed");
  return (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
#else
  return fs::is_symlink(fs::symlink_status(p));
#endif
}
void safeDirectory(const fs::path &p) {
  need(fs::is_directory(p), "missing_store");
  auto abs = fs::absolute(p);
  fs::path walk;
  for (const auto &part : abs) {
    walk /= part;
    if (walk == abs.root_name())
      continue;
    need(!linked(walk), "linked_path_refused");
  }
}
std::unique_ptr<leveldb::DB> open(const fs::path &p) {
  safeDirectory(p);
  leveldb::Options opts;
  opts.create_if_missing = false;
  opts.paranoid_checks = true;
  leveldb::DB *raw = nullptr;
  auto s = leveldb::DB::Open(opts, utf(p), &raw);
  need(s.ok(),
       s.IsIOError() ? "store_locked_or_unavailable" : "store_open_failed");
  return std::unique_ptr<leveldb::DB>(raw);
}
Rows read(leveldb::DB &db) {
  Rows r;
  leveldb::ReadOptions options;
  options.verify_checksums = true;
  std::unique_ptr<leveldb::Iterator> it(db.NewIterator(options));
  for (it->SeekToFirst(); it->Valid(); it->Next())
    r.emplace(it->key().ToString(), it->value().ToString());
  need(it->status().ok(), "store_read_failed");
  return r;
}
void write(leveldb::DB &db, const Rows &puts,
           const std::set<std::string> &deletes) {
  leveldb::WriteBatch batch;
  for (const auto &k : deletes)
    batch.Delete(k);
  for (const auto &[k, v] : puts)
    batch.Put(k, v);
  leveldb::WriteOptions opts;
  opts.sync = true;
  need(db.Write(opts, &batch).ok(), "write_failed_backup_retained");
}

J readJson(const fs::path &p) {
  try {
    return J::parse(file(p));
  } catch (const Error &) {
    throw;
  } catch (...) {
    throw Error("invalid_json");
  }
}
void atomicFile(const fs::path &p, const std::string &bytes) {
  need(!fs::exists(p), "backup_exists");
  auto tmp = p;
  tmp += ".pending";
  need(!fs::exists(tmp), "pending_backup_exists");
#ifdef _WIN32
  HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                         FILE_ATTRIBUTE_NORMAL, nullptr);
  need(h != INVALID_HANDLE_VALUE, "backup_failed");
  DWORD written = 0;
  bool ok =
      WriteFile(h, bytes.data(), (DWORD)bytes.size(), &written, nullptr) &&
      written == bytes.size() && FlushFileBuffers(h);
  CloseHandle(h);
  need(ok, "backup_failed");
  need(MoveFileExW(tmp.c_str(), p.c_str(), MOVEFILE_WRITE_THROUGH) != 0,
       "backup_failed");
#else
  int fd = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
  need(fd >= 0, "backup_failed");
  size_t done = 0;
  while (done < bytes.size()) {
    auto n = ::write(fd, bytes.data() + done, bytes.size() - done);
    if (n <= 0) {
      ::close(fd);
      throw Error("backup_failed");
    }
    done += size_t(n);
  }
  bool ok = fsync(fd) == 0;
  ::close(fd);
  need(ok, "backup_failed");
  fs::rename(tmp, p);
  int dir = ::open(p.parent_path().c_str(), O_RDONLY);
  if (dir >= 0) {
    fsync(dir);
    ::close(dir);
  }
#endif
  need(file(p) == bytes, "backup_verification_failed");
}
std::string context(const fs::path &db) {
  auto profile = db.parent_path().parent_path(), root = profile.parent_path();
  Bytes identity = utf(fs::canonical(db));
  if (db.parent_path().filename() == "Sync Data") {
    auto state = readJson(root / "Local State");
    auto account =
        state.at("profile").at("info_cache").at(utf(profile.filename()));
    auto gaia = account.value("gaia_id", std::string()),
         email = account.value("user_name", std::string());
    // Bind restore to both local profile and account without storing an email
    // or Google identifier in the backup. Signing into another account must
    // not upload this backup's groups to that account.
    identity += blob(1, gaia) + blob(2, email);
  }
  return hex(hash(identity));
}
J backup(const fs::path &root, const fs::path &db, const Rows &selected,
         const std::vector<std::string> &ids, const std::string &operation) {
  fs::create_directories(root);
  safeDirectory(root);
  J entries = J::object();
  for (const auto &[k, v] : selected)
    entries[k] = hex(v);
  J payload = {{"version", 1},     {"profile", context(db)},
               {"created", now()}, {"operation", operation},
               {"ids", ids},       {"entries", entries}};
  J envelope = {{"payload", payload}, {"sha256", hex(hash(payload.dump()))}};
  auto id =
      std::to_string(now()) + "-" + hex(hash(payload.dump())).substr(0, 16);
  atomicFile(root / path(id + ".json"), envelope.dump());
  return {{"id", id},
          {"count", ids.size()},
          {"created", payload["created"]},
          {"operation", operation}};
}
std::pair<J, Rows> loadBackup(const fs::path &root, const fs::path &db,
                              const std::string &id) {
  need(std::regex_match(id, std::regex("[0-9]{13}-[0-9a-f]{16}")),
       "invalid_backup_id");
  auto p = root / path(id + ".json");
  safeDirectory(root);
  need(!linked(p) && fs::file_size(p) < 64 * 1024 * 1024, "invalid_backup");
  auto e = readJson(p);
  auto payload = e.at("payload");
  need(e.at("sha256") == hex(hash(payload.dump())) &&
           payload.at("version") == 1 && payload.at("profile") == context(db),
       "backup_mismatch");
  Rows rows;
  for (auto it = payload.at("entries").begin();
       it != payload.at("entries").end(); ++it) {
    need((starts(it.key(), DATA) && uuid(it.key().substr(DATA.size()))) ||
             (starts(it.key(), META) && uuid(it.key().substr(META.size()))),
         "invalid_backup");
    rows[it.key()] = unhex(it.value().get<std::string>());
  }
  if (payload.at("operation") == "delete") {
    auto ids = payload.at("ids").get<std::vector<std::string>>();
    std::set<std::string> expected(ids.begin(), ids.end());
    auto c = contents(rows);
    need(!ids.empty() && expected.size() == ids.size() &&
             c.groups.size() == ids.size(),
         "invalid_backup");
    for (const auto &id : ids)
      need(uuid(id) && c.groups.count(id), "invalid_backup");
    for (const auto &[id, t] : c.tabs)
      need(expected.count(t.parent), "invalid_backup");
    for (const auto &[k, v] : rows)
      if (starts(k, META))
        need(rows.count(DATA + k.substr(META.size())), "invalid_backup");
  }
  return {payload, rows};
}
// Values from Chromium's EntityMetadata and ClientTagHash. The sync-specifics
// type tag is verified against Chromium's entity_specifics.proto in tests.
constexpr unsigned SPECIFICS_TAG = 1004874;
Bytes specificsHash(const Bytes &specifics) {
  need(SPECIFICS_TAG != 0, "sync_schema_not_verified");
  return b64(hash(blob(SPECIFICS_TAG, specifics), true));
}
Bytes clientHash(const std::string &guid) {
  need(SPECIFICS_TAG != 0, "sync_schema_not_verified");
  return b64(hash(blob(SPECIFICS_TAG, {}) + guid, true));
}
void validateMetadata(const Bytes &raw, const std::string &guid) {
  Proto m(raw);
  need(!m.str(1).empty() && m.str(1) == clientHash(guid),
       "sync_identity_mismatch");
  m.get(2, 2);
  need(m.get(7, 0) && !m.get(15, 2) && !m.get(17, 2) && m.num(3) <= 1 &&
           m.num(4) >= m.num(5) && m.num(4) < uint64_t(INT64_MAX),
       "unsupported_sync_metadata");
}
Bytes pending(const Bytes &raw, const std::string &guid,
              const Bytes *specifics) {
  validateMetadata(raw, guid);
  Proto m(raw);
  if (m.num(4) == m.num(5))
    m.set(10, m.str(9));
  m.set(3, uint64_t(specifics ? 0 : 1));
  m.set(4, std::max(m.num(4), m.num(5)) + 1);
  m.set(8, now());
  m.erase(9);
  m.erase(11);
  m.erase(12);
  m.erase(13);
  if (specifics)
    m.set(9, specificsHash(*specifics));
  return m.encode();
}
Bytes newMetadata(const std::string &guid, const Bytes &specifics) {
  Proto m("");
  m.set(1, clientHash(guid));
  m.set(3, uint64_t(0));
  m.set(4, uint64_t(1));
  m.set(5, uint64_t(0));
  m.set(6, UINT64_MAX);
  m.set(7, now());
  m.set(8, now());
  m.set(9, specificsHash(specifics));
  return m.encode();
}
J scan(const Rows &rows) {
  auto c = contents(rows);
  std::vector<Entity> ordered;
  for (auto &[id, g] : c.groups)
    ordered.push_back(g);
  std::sort(ordered.begin(), ordered.end(), [](auto &a, auto &b) {
    return a.position == b.position ? a.guid < b.guid : a.position < b.position;
  });
  J list = J::array();
  for (auto &g : ordered) {
    size_t count = 0;
    for (auto &[id, t] : c.tabs)
      if (t.parent == g.guid)
        count++;
    list.push_back({{"id", g.guid},
                    {"name", g.title},
                    {"count", 1},
                    {"tabs", count},
                    {"color", g.color},
                    {"protected", g.protectedGroup}});
  }
  return {{"groups", list}, {"snapshot", digest(rows)}};
}

J remove(leveldb::DB &db, const fs::path &dbPath, const fs::path &backupRoot,
         const J &request, bool syncAllowed) {
  auto before = read(db);
  need(request.at("snapshot") == digest(before), "snapshot_changed");
  auto c = contents(before);
  auto ids = request.at("ids").get<std::vector<std::string>>();
  std::set<std::string> selected(ids.begin(), ids.end());
  need(!ids.empty() && ids.size() == selected.size(), "invalid_selection");
  std::set<std::string> keys;
  for (const auto &id : ids) {
    need(uuid(id) && c.groups.count(id), "selection_missing");
    need(!c.groups.at(id).protectedGroup, "open_or_shared_group_refused");
    keys.insert(DATA + id);
    for (const auto &[tid, t] : c.tabs)
      if (t.parent == id)
        keys.insert(DATA + tid);
  }
  Rows saved, puts;
  std::set<std::string> deletes;
  size_t synced = 0;
  for (const auto &k : keys) {
    saved[k] = before.at(k);
    auto guid = k.substr(DATA.size()), mk = META + guid;
    auto entity = parse(k, before.at(k));
    // Chromium deliberately syncs only the group deletion. Deleting its tabs
    // separately can create pending NTPs on peers before the group disappears.
    // Preserve these orphan tabs exactly as Chrome does (30-day retention).
    bool retainTab = !entity.group && before.count(META + entity.parent);
    if (!retainTab)
      deletes.insert(k);
    auto it = before.find(mk);
    if (it != before.end()) {
      need(syncAllowed, "sync_not_verified");
      validateMetadata(it->second, guid);
      saved[mk] = it->second;
      if (!retainTab) {
        puts[mk] = pending(it->second, guid, nullptr);
        synced++;
      }
    }
  }
  if (request.value("preview", false))
    return {{"count", ids.size()},
            {"entities", keys.size()},
            {"synced", synced},
            {"preview", true}};
  auto receipt = backup(backupRoot, dbPath, saved, ids, "delete");
  write(db, puts, deletes);
  auto expected = before;
  for (auto &k : deletes)
    expected.erase(k);
  for (auto &[k, v] : puts)
    expected[k] = v;
  need(read(db) == expected, "verification_failed_backup_retained");
  auto result = scan(expected);
  result["backup"] = receipt;
  result["count"] = ids.size();
  result["synced"] = synced;
  return result;
}
J restore(leveldb::DB &db, const fs::path &dbPath, const fs::path &backupRoot,
          const J &request, bool syncAllowed) {
  auto [manifest, saved] =
      loadBackup(backupRoot, dbPath, request.at("backup").get<std::string>());
  need(manifest.at("operation") == "delete", "not_a_deletion_backup");
  auto before = read(db);
  auto restored = contents(saved);
  auto ids = manifest.at("ids").get<std::vector<std::string>>();
  need(restored.groups.size() == ids.size(), "invalid_backup");
  Rows puts, rollback;
  std::map<std::string, std::string> remap;
  auto restoreId = [&](const std::string &id) {
    auto h = hex(hash("Bonnate.TabGroupSweep.restore-v2/" + context(dbPath) + "/" +
                          request.at("backup").get<std::string>() + "/" + id,
                      true))
                 .substr(0, 32);
    h[12] = '5';
    h[16] = "89ab"[(h[16] >= 'a' ? h[16] - 'a' + 10 : h[16] - '0') & 3];
    return h.substr(0, 8) + "-" + h.substr(8, 4) + "-" + h.substr(12, 4) + "-" +
           h.substr(16, 4) + "-" + h.substr(20);
  };
  for (const auto &[id, g] : restored.groups) {
    need(!before.count(DATA + id), "restore_conflict");
    if (saved.count(META + id)) {
      need(syncAllowed, "sync_not_verified");
      remap[id] = restoreId(id);
    }
  }
  for (const auto &[id, t] : restored.tabs)
    if (remap.count(t.parent))
      remap[id] = restoreId(id);
  size_t synced = 0;
  for (const auto &[k, v] : saved)
    if (starts(k, DATA)) {
      auto e = parse(k, v);
      auto guid = k.substr(DATA.size()), mk = META + guid;
      auto m = before.find(mk), old = saved.find(mk);
      if (remap.count(guid)) {
        // A restored synced group is a fresh creation. Reusing a deleted sync
        // identity can attach Chrome's persisted pending-NTP records on peers.
        // Stable IDs per backup make retries refuse duplicates without a
        // ledger.
        if (!e.group && before.count(k))
          need(parse(k, before.at(k)).specifics == e.specifics,
               "restore_conflict");
        auto id = remap.at(guid);
        need(!before.count(DATA + id) && !before.count(META + id),
             "restore_conflict");
        if (old != saved.end())
          validateMetadata(old->second, guid);
        Proto wrap(v), spec(wrap.str(2));
        spec.set(1, id);
        spec.set(3, now() * 1000 + 11644473600000000ULL);
        if (e.group)
          wrap.erase(3);
        else {
          Proto tab(spec.str(5));
          tab.set(1, remap.at(e.parent));
          spec.set(5, tab.encode());
        }
        wrap.set(2, spec.encode());
        puts[DATA + id] = wrap.encode();
        puts[META + id] = newMetadata(id, spec.encode());
        synced++;
        continue;
      }
      if (auto existing = before.find(k); existing != before.end()) {
        need(!e.group && !before.count(DATA + e.parent) &&
                 parse(k, existing->second).specifics == e.specifics,
             "restore_conflict");
        if (m != before.end()) {
          validateMetadata(m->second, guid);
          need(Proto(m->second).num(3) == 0, "restore_conflict");
          continue;
        }
        if (old == saved.end())
          continue;
        need(syncAllowed, "sync_not_verified");
        puts[mk] = newMetadata(guid, e.specifics);
        synced++;
        continue;
      }
      Bytes data =
          v; // restored groups are closed; remove device-specific open IDs
      if (e.group) {
        Proto wrap(data);
        wrap.erase(3);
        data = wrap.encode();
        e = parse(k, data);
      }
      puts[k] = data;
      if (m != before.end() || old != saved.end()) {
        need(syncAllowed, "sync_not_verified");
        if (m != before.end()) {
          Proto current(m->second);
          need(current.num(3) == 1, "restore_conflict");
          puts[mk] = pending(m->second, guid, &e.specifics);
          rollback[mk] = m->second;
        } else
          puts[mk] = newMetadata(guid, e.specifics);
        synced++;
      }
    }
  need(!puts.empty(), "invalid_backup");
  auto receipt = backup(backupRoot, dbPath, rollback, ids, "before-restore");
  write(db, puts, {});
  auto expected = before;
  for (const auto &[k, v] : puts)
    expected[k] = v;
  need(read(db) == expected, "verification_failed_backup_retained");
  auto result = scan(expected);
  result["backup"] = receipt;
  result["count"] = ids.size();
  result["synced"] = synced;
  result["idMap"] = remap;
  return result;
}

J profiles(const fs::path &root) {
  safeDirectory(root);
  auto state = readJson(root / "Local State");
  J out = J::array();
  if (!state.contains("profile") || !state["profile"].contains("info_cache"))
    return out;
  for (auto it = state["profile"]["info_cache"].begin();
       it != state["profile"]["info_cache"].end(); ++it) {
    auto folder = it.key();
    if (!std::regex_match(folder, std::regex("Default|Profile [0-9]+")))
      continue;
    auto db = root / path(folder) / "Sync Data" / "LevelDB";
    if (fs::is_directory(db))
      out.push_back({{"id", folder},
                     {"name", it.value().value("name", folder)},
                     {"signedIn",
                      !it.value().value("user_name", std::string()).empty()}});
  }
  return out;
}
J request(const J &req) {
  auto root = path(req.at("root").get<std::string>());
  auto backupRoot = path(req.at("backups").get<std::string>());
  auto action = req.at("action").get<std::string>();
  if (action == "status")
    return {{"pids", chromePids(root)}};
  if (action == "profiles")
    return {{"profiles", profiles(root)}, {"running", chromeRunning(root)}};
  closed(root);
  auto folder = req.at("profile").get<std::string>();
  auto list = profiles(root);
  bool known = false;
  for (auto &p : list)
    if (p["id"] == folder)
      known = true;
  need(known, "unknown_profile");
  auto dbPath = root / path(folder) / "Sync Data" / "LevelDB";
  auto db = open(dbPath);
  bool syncAllowed = false;
#ifdef TGS_VERIFIED_SYNC
  syncAllowed = true;
#endif
#ifdef TGS_TESTING
  // Test runner opts in per request; production has no request-level override.
  syncAllowed = req.value("testSync", false);
#endif
  if (action == "scan")
    return scan(read(*db));
  if (action == "delete" || action == "preview") {
    auto r = req;
    if (action == "preview")
      r["preview"] = true;
    return remove(*db, dbPath, backupRoot, r, syncAllowed);
  }
  if (action == "restore")
    return restore(*db, dbPath, backupRoot, req, syncAllowed);
  if (action == "backups") {
    J out = J::array();
    if (fs::is_directory(backupRoot)) {
      safeDirectory(backupRoot);
      for (auto &f : fs::directory_iterator(backupRoot))
        if (f.path().extension() == ".json") {
          try {
            auto id = f.path().stem().string();
            auto [m, r] = loadBackup(backupRoot, dbPath, id);
            if (m["operation"] == "delete") {
              J names = J::array();
              for (const auto &[guid, g] : contents(r).groups)
                names.push_back(g.title);
              out.push_back({{"id", id},
                             {"created", m["created"]},
                             {"count", m["ids"].size()},
                             {"names", names}});
            }
          } catch (...) {
          }
        }
    }
    std::sort(out.begin(), out.end(),
              [](auto &a, auto &b) { return a["created"] > b["created"]; });
    return {{"backups", out}};
  }
  throw Error("unknown_action");
}
} // namespace sweep

extern "C" const char *sweep_request(const char *input) {
  static std::mutex mutex;
  std::lock_guard<std::mutex> lock(mutex);
  sweep::J out;
  try {
    auto req = sweep::J::parse(input);
    out = sweep::request(req);
    out["ok"] = true;
  } catch (const sweep::Error &e) {
    out = {{"ok", false}, {"error", e.what()}};
  } catch (...) {
    out = {{"ok", false}, {"error", "invalid_request_or_store"}};
  }
  auto text = out.dump();
  auto result = new char[text.size() + 1];
  std::memcpy(result, text.c_str(), text.size() + 1);
  return result;
}
extern "C" void sweep_free(const char *response) { delete[] response; }
