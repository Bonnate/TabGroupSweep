// Integration tests exercise the same implementation against real LevelDB
// stores. No browser account, token, or user profile is needed for this suite.
#include "engine.cpp"
#include <functional>
#include <iostream>
using namespace sweep;
const std::string G1 = "11111111-1111-4111-8111-111111111111",
                  G2 = "22222222-2222-4222-8222-222222222222",
                  T1 = "33333333-3333-4333-8333-333333333333",
                  T2 = "44444444-4444-4444-8444-444444444444";
Bytes group(const std::string &id, const std::string &title,
            bool opened = false) {
  auto specific = blob(1, id) + scalar(2, now() * 1000 + 11644473600000000ULL) +
                  scalar(3, now() * 1000 + 11644473600000000ULL) +
                  blob(4, blob(2, title) + scalar(3, 5) + scalar(4, 0));
  auto out = scalar(1, 1) + blob(2, specific);
  if (opened)
    out += blob(3, blob(1, "native-local-id"));
  return out;
}
Bytes tab(const std::string &id, const std::string &parent) {
  return scalar(1, 1) +
         blob(2, blob(1, id) + blob(5, blob(1, parent) + scalar(2, 0) +
                                           blob(3, "https://example.com/") +
                                           blob(4, "TGS test tab")));
}
Bytes metadata(const std::string &id, const Bytes &data) {
  auto e = parse(DATA + id, data);
  Proto m(newMetadata(id, e.specifics));
  m.set(2, Bytes("server-test-" + id));
  m.set(4, uint64_t(7));
  m.set(5, uint64_t(7));
  m.set(6, uint64_t(1234));
  m.set(40, Bytes("preserve-unknown"));
  return m.encode();
}
fs::path suiteRoot;
int cases = 0;
struct Fixture {
  fs::path dbPath, backups;
  Rows original;
  Fixture(const std::string &name, bool sync = false, bool opened = false) {
    auto root = suiteRoot / path(name);
    dbPath = root / "LevelDB";
    backups = root / "backups";
    fs::create_directories(dbPath);
    leveldb::Options o;
    o.create_if_missing = true;
    leveldb::DB *raw = nullptr;
    need(leveldb::DB::Open(o, utf(dbPath), &raw).ok(), "fixture_failed");
    std::unique_ptr<leveldb::DB> db(raw);
    original = {{DATA + G1, group(G1, "✅ Same name", opened)},
                {DATA + G2, group(G2, "✅ Same name")},
                {DATA + T1, tab(T1, G1)},
                {DATA + T2, tab(T2, G2)},
                {"sessions-dt-preserve", "untouched-session"},
                {PREFIX + "GlobalMetadata", "untouched-global"}};
    if (sync) {
      original[META + G1] = metadata(G1, original.at(DATA + G1));
      original[META + T1] = metadata(T1, original.at(DATA + T1));
    }
    write(*db, original, {});
  }
  J selection(leveldb::DB &db) {
    return {{"ids", J::array({G1})}, {"snapshot", digest(read(db))}};
  }
};
void check(bool v, const char *message) {
  if (!v)
    throw Error(message);
}
void refusal(const std::function<void()> &f, const std::string &expected) {
  try {
    f();
  } catch (const Error &e) {
    check(e.what() == expected, "wrong_refusal");
    return;
  }
  throw Error("did_not_refuse");
}
void test(const char *name, const std::function<void()> &f) {
  f();
  cases++;
  std::cout << "PASS " << name << "\n";
}
void suite() {
  test("synced group deletion retains tab data and metadata like Chrome", [] {
    Fixture f("orphan-retention", true);
    auto db = open(f.dbPath);
    remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    auto rows = read(*db);
    check(!rows.count(DATA + G1) &&
              rows.at(DATA + T1) == f.original.at(DATA + T1) &&
              rows.at(META + T1) == f.original.at(META + T1),
          "tab_was_deleted");
  });
  test("restore refuses an orphan tab changed after the backup", [] {
    Fixture f("orphan-conflict", true);
    auto db = open(f.dbPath);
    auto r = remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    Proto wrap(f.original.at(DATA + T1)), spec(wrap.str(2)), t(spec.str(5));
    t.set(4, Bytes("changed remotely"));
    spec.set(5, t.encode());
    wrap.set(2, spec.encode());
    write(*db, {{DATA + T1, wrap.encode()}}, {});
    auto prior = read(*db);
    refusal(
        [&] {
          restore(*db, f.dbPath, f.backups, {{"backup", r["backup"]["id"]}},
                  true);
        },
        "restore_conflict");
    check(read(*db) == prior, "conflict_wrote");
  });
  test("protobuf truncation and duplicate fields refused", [] {
    refusal([] { Proto p(Bytes("\x0a\x7f", 2)); }, "unsupported_record");
    refusal(
        [] {
          Proto p(scalar(4, 1) + scalar(4, 2));
          p.num(4);
        },
        "unsupported_record");
  });
  test("legacy optional wrapper version is read without rewriting", [] {
    auto raw = group(G1, "legacy");
    Proto p(raw);
    p.erase(1);
    auto legacy = p.encode();
    auto e = parse(DATA + G1, legacy);
    check(e.group && e.title == "legacy" && legacy == p.encode(),
          "legacy_schema");
  });
  test("isolated Chrome data roots are distinguished conservatively", [] {
    auto root = fs::absolute(suiteRoot / "normal-root");
    check(targetsRoot({"chrome.exe", "--profile-directory=Default"}, root),
          "default_process");
    check(targetsRoot({"chrome.exe", "--user-data-dir=" + utf(root)}, root),
          "same_root");
    check(
        !targetsRoot({"chrome.exe", "--user-data-dir=" +
                                        utf(root.parent_path() / "other root")},
                     root),
        "isolated_root");
    check(!targetsRoot({"chrome.exe", "--user-data-dir",
                        utf(root.parent_path() / "other root")},
                       root),
          "separate_switch");
    check(targetsRoot({"chrome.exe", "--user-data-dir=relative"}, root),
          "ambiguous_root");
    check(targetsRoot(
              {"chrome.exe", "--user-data-dir=/a", "--user-data-dir=/b"}, root),
          "duplicate_switch");
  });
  test("non-ASCII profile and backup paths round-trip", [] {
    Fixture f("사용자-日本語-😀");
    auto db = open(f.dbPath);
    auto r = remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    restore(*db, f.dbPath, f.backups, {{"backup", r["backup"]["id"]}}, true);
    check(read(*db) == f.original, "unicode_paths");
  });
  test("unknown fields survive metadata edits", [] {
    auto d = group(G1, "a");
    auto m = metadata(G1, d);
    auto changed = Proto(pending(m, G1, nullptr));
    check(changed.str(40) == "preserve-unknown" && changed.num(4) == 8 &&
              changed.num(5) == 7 && changed.num(3) == 1,
          "bad_tombstone");
  });
  test("snapshot change produces no writes or backup", [] {
    Fixture f("stale");
    auto db = open(f.dbPath);
    auto req = f.selection(*db);
    write(*db, {{"unrelated-new", "new"}}, {});
    auto prior = read(*db);
    refusal([&] { remove(*db, f.dbPath, f.backups, req, true); },
            "snapshot_changed");
    check(prior == read(*db) && !fs::exists(f.backups), "stale_wrote");
  });
  test("same-name groups selected by exact GUID", [] {
    Fixture f("identity");
    auto db = open(f.dbPath);
    auto result = remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    auto rows = read(*db);
    check(!rows.count(DATA + G1) && !rows.count(DATA + T1) &&
              rows.at(DATA + G2) == f.original.at(DATA + G2) &&
              rows.at(DATA + T2) == f.original.at(DATA + T2),
          "wrong_group_deleted");
    check(rows.at("sessions-dt-preserve") == "untouched-session" &&
              rows.at(PREFIX + "GlobalMetadata") == "untouched-global",
          "other_data_changed");
    check(result["count"] == 1, "count");
  });
  test("preview creates neither writes nor backup", [] {
    Fixture f("preview", true);
    auto db = open(f.dbPath);
    auto req = f.selection(*db);
    req["preview"] = true;
    auto r = remove(*db, f.dbPath, f.backups, req, true);
    check(read(*db) == f.original && !fs::exists(f.backups) && r["synced"] == 1,
          "preview_wrote");
  });
  test("open group is refused before backup", [] {
    Fixture f("opened", false, true);
    auto db = open(f.dbPath);
    refusal([&] { remove(*db, f.dbPath, f.backups, f.selection(*db), true); },
            "open_or_shared_group_refused");
    check(read(*db) == f.original && !fs::exists(f.backups), "opened_wrote");
  });
  test("unverified sync policy refuses before write", [] {
    Fixture f("policy", true);
    auto db = open(f.dbPath);
    refusal([&] { remove(*db, f.dbPath, f.backups, f.selection(*db), false); },
            "sync_not_verified");
    check(read(*db) == f.original && !fs::exists(f.backups), "policy_wrote");
  });
  test("metadata identity mismatch refuses entire batch", [] {
    Fixture f("badmeta", true);
    auto db = open(f.dbPath);
    write(*db, {{META + T1, metadata(G2, f.original.at(DATA + G2))}}, {});
    auto before = read(*db);
    refusal([&] { remove(*db, f.dbPath, f.backups, f.selection(*db), true); },
            "sync_identity_mismatch");
    check(read(*db) == before && !fs::exists(f.backups), "bad_meta_wrote");
  });
  test("LevelDB lock cannot be bypassed", [] {
    Fixture f("locked");
    auto first = open(f.dbPath);
    refusal([&] { auto second = open(f.dbPath); },
            "store_locked_or_unavailable");
  });
  test("backup bytes verified and local restore preserves later groups", [] {
    Fixture f("restore");
    auto db = open(f.dbPath);
    auto result = remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    write(*db, {{"unrelated-later", "keep me"}}, {});
    auto restoreResult = restore(*db, f.dbPath, f.backups,
                                 {{"backup", result["backup"]["id"]}}, true);
    auto back = read(*db);
    for (auto &[k, v] : f.original)
      check(back.at(k) == v, "restore_mismatch");
    check(back.at("unrelated-later") == "keep me" &&
              restoreResult["count"] == 1,
          "restore_overwrote_other");
  });
  test("backup belongs to exactly one profile", [] {
    Fixture a("profile-a"), b("profile-b");
    auto db = open(a.dbPath);
    auto result = remove(*db, a.dbPath, a.backups, a.selection(*db), true);
    refusal(
        [&] {
          loadBackup(a.backups, b.dbPath,
                     result["backup"]["id"].get<std::string>());
        },
        "backup_mismatch");
  });
  test("backup cannot cross an account change within the same profile", [] {
    Fixture f("account-binding");
    auto root = suiteRoot / "account-user-data";
    auto destination = root / "Default" / "Sync Data" / "LevelDB";
    fs::create_directories(destination.parent_path());
    fs::rename(f.dbPath, destination);
    f.dbPath = destination;
    auto state = J{{"profile",
                    {{"info_cache",
                      {{"Default",
                        {{"user_name", "account-a@example.invalid"},
                         {"gaia_id", "test-a"}}}}}}}};
    {
      std::ofstream out(root / "Local State");
      out << state.dump();
    }
    auto db = open(f.dbPath);
    auto r = remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    state["profile"]["info_cache"]["Default"]["user_name"] =
        "account-b@example.invalid";
    {
      std::ofstream out(root / "Local State");
      out << state.dump();
    }
    refusal(
        [&] {
          restore(*db, f.dbPath, f.backups, {{"backup", r["backup"]["id"]}},
                  true);
        },
        "backup_mismatch");
  });
  test("valid-checksum backup still refuses unrelated entity injection", [] {
    Fixture f("closure");
    auto db = open(f.dbPath);
    auto r = remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    auto p = f.backups / path(r["backup"]["id"].get<std::string>() + ".json");
    auto envelope = readJson(p);
    envelope["payload"]["entries"][DATA + T2] = hex(tab(T2, G2));
    envelope["sha256"] = hex(hash(envelope["payload"].dump()));
    {
      std::ofstream out(p);
      out << envelope.dump();
    }
    refusal(
        [&] {
          restore(*db, f.dbPath, f.backups, {{"backup", r["backup"]["id"]}},
                  true);
        },
        "invalid_backup");
  });
  test("tampered backup is refused before restore", [] {
    Fixture f("tamper");
    auto db = open(f.dbPath);
    auto r = remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    auto p = f.backups / path(r["backup"]["id"].get<std::string>() + ".json");
    auto envelope = readJson(p);
    envelope["payload"]["entries"][DATA + G1] = "00";
    std::ofstream out(p);
    out << envelope.dump();
    out.close();
    auto before = read(*db);
    refusal(
        [&] {
          restore(*db, f.dbPath, f.backups, {{"backup", r["backup"]["id"]}},
                  true);
        },
        "backup_mismatch");
    check(before == read(*db), "tamper_wrote");
  });
  test("restore never overwrites an existing entity", [] {
    Fixture f("conflict");
    auto db = open(f.dbPath);
    auto r = remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    write(*db, {{DATA + G1, group(G1, "changed elsewhere")}}, {});
    auto before = read(*db);
    refusal(
        [&] {
          restore(*db, f.dbPath, f.backups, {{"backup", r["backup"]["id"]}},
                  true);
        },
        "restore_conflict");
    check(before == read(*db), "conflict_wrote");
  });
  test("synced restore creates fresh identities and preserves acknowledged "
       "tombstones",
       [] {
         Fixture f("sync-restore", true);
         auto db = open(f.dbPath);
         auto r = remove(*db, f.dbPath, f.backups, f.selection(*db), true);
         auto tomb = read(*db);
         Proto ack(tomb.at(META + G1));
         ack.set(5, uint64_t(8));
         ack.set(6, uint64_t(2222));
         write(*db, {{META + G1, ack.encode()}}, {});
         auto restored = restore(*db, f.dbPath, f.backups,
                                 {{"backup", r["backup"]["id"]}}, true);
         auto rows = read(*db);
         auto id = restored["idMap"][G1].get<std::string>();
         Proto m(rows.at(META + id)), old(rows.at(META + G1));
         check(id != G1 && m.num(3) == 0 && m.num(4) == 1 && m.num(5) == 0 &&
                   m.num(6) == UINT64_MAX && old.num(3) == 1 &&
                   old.num(6) == 2222,
               "stale_sync_restore");
         check(m.str(9) == specificsHash(
                               parse(DATA + id, rows.at(DATA + id)).specifics),
               "bad_specifics_hash");
         auto prior = rows;
         refusal(
             [&] {
               restore(*db, f.dbPath, f.backups,
                       {{"backup", r["backup"]["id"]}}, true);
             },
             "restore_conflict");
         check(read(*db) == prior, "duplicate_restore");
       });
  test("acknowledged and cleared tombstones recreate pending metadata", [] {
    Fixture f("cleared", true);
    auto db = open(f.dbPath);
    auto r = remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    write(*db, {}, {META + G1, META + T1});
    auto result = restore(*db, f.dbPath, f.backups,
                          {{"backup", r["backup"]["id"]}}, true);
    auto rows = read(*db);
    Proto m(rows.at(META + result["idMap"][G1].get<std::string>()));
    check(m.num(4) == 1 && m.num(5) == 0 && m.num(6) == UINT64_MAX &&
              m.str(2).empty(),
          "not_new_entity");
  });
  test("unknown schema cannot be modified", [] {
    Fixture f("schema");
    auto db = open(f.dbPath);
    Proto p(f.original.at(DATA + G2));
    p.set(1, uint64_t(99));
    write(*db, {{DATA + G2, p.encode()}}, {});
    auto before = read(*db);
    refusal([&] { remove(*db, f.dbPath, f.backups, f.selection(*db), true); },
            "unsupported_schema");
    check(before == read(*db), "schema_wrote");
  });
  test("backup directory failure prevents deletion", [] {
    Fixture f("backup-fail");
    auto db = open(f.dbPath);
    std::ofstream out(f.backups);
    out << "file";
    out.close();
    auto before = read(*db);
    bool failed = false;
    try {
      remove(*db, f.dbPath, f.backups, f.selection(*db), true);
    } catch (...) {
      failed = true;
    }
    check(failed && read(*db) == before, "backup_failure_deleted");
  });
  test("independent real stores model deletion and restore sync payloads", [] {
    Fixture a("peer-a", true), b("peer-b", true);
    auto ad = open(a.dbPath), bd = open(b.dbPath);
    auto r = remove(*ad, a.dbPath, a.backups, a.selection(*ad), true);
    auto first = read(*ad);
    std::set<std::string> deletes;
    for (auto &[k, v] : first)
      if (starts(k, META) && Proto(v).num(3) == 1)
        deletes.insert(DATA + k.substr(META.size()));
    write(*bd, {}, deletes);
    check(contents(read(*bd)).groups.size() == 1, "peer_delete");
    restore(*ad, a.dbPath, a.backups, {{"backup", r["backup"]["id"]}}, true);
    auto restored = read(*ad);
    Rows upload;
    for (auto &[k, v] : restored)
      if (starts(k, DATA))
        upload[k] = v;
    write(*bd, upload, {});
    check(contents(read(*bd)).groups.size() == 2, "peer_restore");
  });
}
J integration(const J &req) {
  auto root = path(req.at("root").get<std::string>()),
       backupRoot = path(req.at("backups").get<std::string>());
  closed(root);
  auto folder = req.at("profile").get<std::string>();
  need(std::regex_match(folder, std::regex("Default|Profile [0-9]+")),
       "unknown_profile");
  auto dbPath = root / path(folder) / "Sync Data" / "LevelDB";
  auto db = open(dbPath);
  auto rows = read(*db);
  auto mode = req.at("mode").get<std::string>();
  if (mode == "diagnose") {
    J versions = J::object();
    size_t count = 0;
    for (auto &[k, v] : rows)
      if (starts(k, DATA)) {
        Proto p(v);
        auto f = p.get(1, 0);
        auto version = f ? std::to_string(f->number) : "unset";
        versions[version] = versions.value(version, 0) + 1;
        count++;
      }
    return {{"ok", true}, {"versions", versions}, {"entities", count}};
  }
  auto c = contents(rows);
  auto ids = req.at("ids").get<std::vector<std::string>>();
  need(!ids.empty(), "invalid_selection");
  const auto isFixture = [](const Entity &e) {
    return e.group && e.title.find("TGS integration ") != std::string::npos;
  };
  if (mode == "seed") {
    need(ids.size() == 6, "invalid_fixture");
    for (const auto &id : ids)
      need(uuid(id) && !rows.count(DATA + id) && !rows.count(META + id),
           "fixture_collision");
    uint64_t lastPosition = 0;
    for (const auto &[id, g] : c.groups)
      lastPosition = std::max(lastPosition, g.position);
    Rows puts;
    for (size_t i = 0; i < 3; i++) {
      auto g =
          group(ids[i],
                (i < 2 ? "✅ " : "📌 ") + std::string("TGS integration ") +
                    req.at("run").get<std::string>() + " " + std::to_string(i));
      Proto wrapper(g), specific(wrapper.str(2)), groupFields(specific.str(4));
      groupFields.set(4, lastPosition + i + 1);
      specific.set(4, groupFields.encode());
      wrapper.set(2, specific.encode());
      g = wrapper.encode();
      auto t = tab(ids[i + 3], ids[i]);
      puts[DATA + ids[i]] = g;
      puts[DATA + ids[i + 3]] = t;
      if (req.value("sync", false)) {
        puts[META + ids[i]] =
            newMetadata(ids[i], parse(DATA + ids[i], g).specifics);
        puts[META + ids[i + 3]] =
            newMetadata(ids[i + 3], parse(DATA + ids[i + 3], t).specifics);
      }
    }
    auto receipt = backup(backupRoot, dbPath, {}, ids, "integration-create");
    write(*db, puts, {});
    auto expected = rows;
    for (auto &[k, v] : puts)
      expected[k] = v;
    need(read(*db) == expected, "fixture_write_mismatch");
    return {{"ok", true}, {"created", 3}, {"backup", receipt}};
  }
  if (mode == "inspect") {
    J fixtures = J::array();
    J fixtureTabs = J::array();
    Rows unrelated;
    size_t tracked = 0, valid = 0;
    for (const auto &[id, g] : c.groups) {
      if (!isFixture(g))
        unrelated[DATA + id] = rows.at(DATA + id);
      else
        fixtures.push_back(
            {{"id", id}, {"name", g.title}, {"protected", g.protectedGroup}});
    }
    for (const auto &[id, t] : c.tabs)
      if (c.groups.count(t.parent) && !isFixture(c.groups.at(t.parent)))
        unrelated[DATA + id] = rows.at(DATA + id);
      else if (c.groups.count(t.parent) && isFixture(c.groups.at(t.parent))) {
        Proto tabFields(Proto(t.specifics).str(5));
        fixtureTabs.push_back(
            {{"id", id},
             {"parent", t.parent},
             {"expectedUrl", tabFields.str(3) == "https://example.com/"},
             {"urlHash", hex(hash(tabFields.str(3)))},
             {"position", t.position}});
      }
    for (const auto &[k, v] : rows)
      if (starts(k, META)) {
        tracked++;
        try {
          validateMetadata(v, k.substr(META.size()));
          valid++;
        } catch (...) {
        }
      }
    J metadata = J::array();
    for (const auto &id : ids) {
      auto m = rows.find(META + id);
      if (m != rows.end()) {
        Proto p(m->second);
        metadata.push_back({{"id", id},
                            {"deleted", p.num(3)},
                            {"sequence", p.num(4)},
                            {"acked", p.num(5)},
                            {"serverVersion", p.num(6)},
                            {"hasServerId", !p.str(2).empty()},
                            {"hashValid", p.str(1) == clientHash(id)}});
      }
    }
    return {{"ok", true},
            {"groups", fixtures},
            {"tabs", fixtureTabs},
            {"metadata", metadata},
            {"unrelatedHash", digest(unrelated)},
            {"unrelatedCount", c.groups.size() - fixtures.size()},
            {"tracked", tracked},
            {"validIdentities", valid}};
  }
  if (mode == "delete") {
    for (const auto &id : ids)
      need(c.groups.count(id) && isFixture(c.groups.at(id)),
           "non_fixture_refused");
    auto input = J{{"ids", ids}, {"snapshot", digest(rows)}};
    auto result = remove(*db, dbPath, backupRoot, input, true);
    result.erase("groups");
    result["ok"] = true;
    return result;
  }
  if (mode == "restore") {
    auto [manifest, saved] =
        loadBackup(backupRoot, dbPath, req.at("backup").get<std::string>());
    auto backed = contents(saved);
    for (auto &[id, g] : backed.groups)
      need(isFixture(g), "non_fixture_refused");
    auto result = restore(*db, dbPath, backupRoot, req, true);
    result.erase("groups");
    result["ok"] = true;
    return result;
  }
  throw Error("unknown_fixture_mode");
}
int main(int argc, char **argv) {
  try {
    if (argc == 2 && std::string(argv[1]) == "--integration") {
      std::string input((std::istreambuf_iterator<char>(std::cin)), {});
      try {
        std::cout << integration(J::parse(input)).dump() << std::endl;
      } catch (const std::exception &e) {
        std::cout << J{{"ok", false}, {"error", e.what()}}.dump() << std::endl;
        return 1;
      }
      return 0;
    }
    if (argc == 2 && std::string(argv[1]) == "--request") {
      std::string input((std::istreambuf_iterator<char>(std::cin)), {});
      auto output = sweep_request(input.c_str());
      std::cout << output << std::endl;
      sweep_free(output);
      return 0;
    }
    suiteRoot = fs::current_path() / "store-test-artifacts" /
                path(std::to_string(now()));
    fs::create_directories(suiteRoot);
    suite();
    std::cout << "PASS " << cases << " store integration scenarios\n";
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "FAIL " << e.what() << std::endl;
    return 1;
  }
}
