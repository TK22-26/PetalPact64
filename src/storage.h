#pragma once
#include "preferences.h"
#include <filesystem>
#include <memory>
#include <chrono>
#ifdef _WIN32
#include <shobjidl.h>
#else
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace storage {
namespace fs=std::filesystem;
using Data=std::vector<uint8_t>;

struct Edition {
    std::string id;
    std::string hash;
};

inline std::string display(const fs::path& path) {
    const auto s=path.u8string();
    return {s.begin(),s.end()};
}

inline fs::path executable() {
#ifdef _WIN32
    wchar_t name[32768]{};
    auto n=GetModuleFileNameW(nullptr,name,32768);
    if (!n || n>=32768) throw std::runtime_error("Cannot locate the game executable");
    return name;
#else
    // AppImages mount a temporary, read-only AppDir. Store preferences
    // next to the original executable, outside the mount.
    const char* image=std::getenv("APPIMAGE");
    const char* dir=std::getenv("APPDIR");
    const auto exe=fs::read_symlink("/proc/self/exe");
    if (image && dir && fs::path(image).is_absolute() && fs::path(dir)==exe.parent_path())
        return image;
    return exe;
#endif
}

inline bool same(const fs::path& a,const fs::path& b) {
    std::error_code ec;
    if (fs::equivalent(a,b,ec) && !ec) return true;
    auto x=fs::weakly_canonical(a), y=fs::weakly_canonical(b);
#ifdef _WIN32
    return CompareStringOrdinal(x.c_str(),-1,y.c_str(),-1,TRUE)==CSTR_EQUAL;
#else
    return x==y;
#endif
}

// Only inspect the game's own files. Never follow a link into unrelated data.
inline bool check(const fs::path& path,bool directory=false) {
#ifdef _WIN32
    auto attr=GetFileAttributesW(path.c_str());
    if (attr!=INVALID_FILE_ATTRIBUTES && (attr&FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("Linked data paths are not supported");
#endif
    const auto state=fs::symlink_status(path);
    if (!fs::exists(state)) return false;
    if (directory ? !fs::is_directory(state) : !fs::is_regular_file(state))
        throw std::runtime_error("Unexpected file type or link in the data folder");
    return true;
}

inline void prepare(const fs::path& root) {
    fs::create_directories(root);
    for (const auto* dir:{"saves","system","operations"}) {
        if (!check(root/dir,true)) fs::create_directory(root/dir);
    }
    check(root/"settings.json");
    check(root/"operations"/"session.log");
}

struct Session {
#ifdef _WIN32
    HANDLE file=INVALID_HANDLE_VALUE;
#else
    int file=-1;
#endif
    Session(const Session&)=delete;
    Session& operator=(const Session&)=delete;
    explicit Session(const fs::path& root) {
        auto path=root/"operations"/"session.lock";
        check(path);
#ifdef _WIN32
        file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_FLAG_DELETE_ON_CLOSE,nullptr);
        if (file!=INVALID_HANDLE_VALUE) return;
#else
        file=::open(path.c_str(),O_CREAT|O_RDWR|O_NOFOLLOW|O_CLOEXEC,0600);
        if (file>=0) {
            if (!flock(file,LOCK_EX|LOCK_NB)) return;
            ::close(file);
        }
#endif
        throw std::runtime_error("Another session is using this profile or it is read-only");
    }
    ~Session() {
#ifdef _WIN32
        CloseHandle(file);
#else
        ::close(file);
#endif
    }
};

inline fs::path location() { return executable().parent_path()/"storage-location.txt"; }
inline fs::path resolve(const fs::path& assigned,bool portable,const fs::path& fallback) {
    if (!assigned.empty()) return fs::absolute(assigned);
    const auto marker=location(),base=marker.parent_path();
    if (portable) return base/"userdata";
    if (check(marker)) {
        const auto size=fs::file_size(marker);
        if (!size || size>131072) throw std::runtime_error("Invalid storage-location.txt");
        std::string raw(size_t(size),'\0');
        std::ifstream file(marker,std::ios::binary);
        if (!file.read(raw.data(),std::streamsize(size))) throw std::runtime_error("Cannot read storage-location.txt");
        while (!raw.empty() && (raw.back()=='\r' || raw.back()=='\n')) raw.pop_back();
        if (raw.empty() || raw.find_first_of("\r\n\0",0,3)!=std::string::npos)
            throw std::runtime_error("Invalid folder in storage-location.txt");
        fs::path folder(std::u8string(raw.begin(),raw.end()));
        if (!folder.is_absolute()) {
            folder=folder.lexically_normal();
            if (folder.has_root_path() || *folder.begin()=="..")
                throw std::runtime_error("Relative storage must be inside the game folder");
            folder=base/folder;
        }
        if (!check(folder,true))
            throw std::runtime_error("Your selected data folder is missing. Reconnect it or check storage-location.txt.");
        return fs::canonical(folder);
    }
    if (check(base/"portable.txt")) return base/"userdata";
    if (fallback.empty()) throw std::runtime_error("Missing local data directory");
    return fs::absolute(fallback);
}

inline fs::path imported(const fs::path& root,const std::vector<Edition>& games) {
    fs::path result;
    if (check(root/"roms",true)) for (const auto& game:games) {
        auto path=root/"roms"/(game.id+".z64");
        if (check(path)) {
            if (!result.empty()) return {}; // Let the player choose between editions.
            result=path;
        }
    }
    return result;
}

struct Staged {
    fs::path root;
    std::vector<fs::path> files;
    explicit Staged(const fs::path& destination) {
        auto key=std::chrono::steady_clock::now().time_since_epoch().count();
        root=destination/(".import-"+std::to_string(key));
        if (!fs::create_directory(root)) throw std::runtime_error("Storage is busy");
    }
    fs::path add(const fs::path& name) {
        files.push_back(name);
        return root/std::to_string(files.size());
    }
    void publish(const fs::path& destination) {
        for (size_t i=0;i<files.size();++i) {
            auto src=root/std::to_string(i+1),to=destination/files[i];
#ifdef _WIN32
            if (!MoveFileExW(src.c_str(),to.c_str(),MOVEFILE_WRITE_THROUGH))
#else
            if (::renameat2(AT_FDCWD,src.c_str(),AT_FDCWD,to.c_str(),RENAME_NOREPLACE))
#endif
                throw std::runtime_error("Could not add files. Your data location has not changed.");
        }
    }
    ~Staged() {
        std::error_code ec;
        for (size_t i=1;i<=files.size();++i) fs::remove(root/std::to_string(i),ec);
        fs::remove(root,ec);
    }
};

// The game is paused and its current profile is locked. Take the other
// session lock too. Publish complete files only, then switch the pointer.
template<class ReadVerified>
fs::path migrate(const fs::path& current,const fs::path& selected,
                 const std::vector<Edition>& games,const std::string& active,
                 const fs::path& cartridge,size_t saveSize,const Settings& prefs,
                 bool hasEnglish,ReadVerified readVerified) {
    if (!check(selected,true)) throw std::runtime_error("Choose an existing folder");
    const auto target=fs::canonical(selected);
    if (same(current,target)) return {};
    const auto marker=location();
    check(marker);
    const auto base=fs::canonical(marker.parent_path());
    auto relative=target.lexically_relative(base);
    auto path=target;
    if (!relative.empty() && *relative.begin()!="..") path=relative;
    auto bytes=path.generic_u8string();
    std::string entry(bytes.begin(),bytes.end());
    if (entry.find_first_of("\r\n")!=std::string::npos) throw std::runtime_error("Invalid folder name");
    prepare(target);
    Session lock(target);
    Staged stage(target);
    if (!check(target/"roms",true)) fs::create_directory(target/"roms");
    check(current/"roms",true);
    check(current/"saves",true);
    if (check(target/"settings.json")) {
        Settings probe;
        loadSettings(target/"settings.json",probe,hasEnglish);
    } else if (check(current/"settings.json")) {
        Settings probe;
        loadSettings(current/"settings.json",probe,hasEnglish);
        fs::copy_file(current/"settings.json",stage.add("settings.json"));
    } else saveSettings(stage.add("settings.json"),prefs,hasEnglish);

    fs::path play;
    for (const auto& game:games) {
        const auto save=fs::path("saves")/(game.id+".srm");
        if (check(target/save)) {
            if (fs::file_size(target/save)!=saveSize)
                throw std::runtime_error("A destination save has the wrong size. It has been preserved.");
        } else if (check(current/save)) {
            if (fs::file_size(current/save)!=saveSize)
                throw std::runtime_error("A source save has the wrong size. It has been preserved.");
            fs::copy_file(current/save,stage.add(save));
        }
        const auto file=fs::path("roms")/(game.id+".z64");
        const bool playing=active==game.id;
        if (playing) play=target/file;
        if (check(target/file)) {
            readVerified(target/file,game.hash);
        } else if (playing || check(current/file)) {
            auto data=readVerified(playing ? cartridge : current/file,game.hash);
            const auto out=stage.add(file);
            std::ofstream stream(out,std::ios::binary);
            stream.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size()));
            stream.close();
            if (!stream) throw std::runtime_error("Could not copy the cartridge");
            readVerified(out,game.hash);
        }
    }
    if (play.empty()) throw std::runtime_error("Unsupported cartridge");
    stage.publish(target);
    preferences_detail::replace(marker,entry+"\n");
    return play;
}

inline void restart(const fs::path& rom,bool portable=false) {
#ifdef _WIN32
    auto exe=executable();
    auto command=L"\""+exe.wstring()+L"\" --play --rom=\""+rom.wstring()+L"\"";
    if (portable) command+=L" --portable";
    STARTUPINFOW start{};
    start.cb=sizeof start;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&start,&process))
        throw std::runtime_error("Could not restart automatically. Please reopen the game.");
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
#else
    // Reuse the running AppDir and its mount through exec.
    const auto exe=fs::read_symlink("/proc/self/exe");
    if (portable)
        ::execl(exe.c_str(),exe.c_str(),"--portable","--play","--rom",rom.c_str(),static_cast<char*>(nullptr));
    else ::execl(exe.c_str(),exe.c_str(),"--play","--rom",rom.c_str(),static_cast<char*>(nullptr));
    throw std::runtime_error("Could not restart automatically. Please reopen the game.");
#endif
}
} // namespace storage
