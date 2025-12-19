#include <lv_localfs.h>
#include <lvgl.h>
#include <cstdio>
#include <cstring>
#include <string>

#ifndef LV_LOCALFS_ROOT_PATH
#define LV_LOCALFS_ROOT_PATH "SDL_Simulator/access"
#endif

namespace {
static std::string join_root(const char* rel) {
    std::string root = LV_LOCALFS_ROOT_PATH;
    if (!root.empty() && root.back() != '/' && root.back() != '\\')
        root.push_back('/');
    return root + rel;
}

static void* localfs_open(lv_fs_drv_t* drv,
                          const char* path,
                          lv_fs_mode_t mode) {
    (void)drv;
    const char* fmode = "rb";
    if (mode == LV_FS_MODE_WR)
        fmode = "wb";
    else if (mode == (LV_FS_MODE_WR | LV_FS_MODE_RD))
        fmode = "r+b";
    else if (mode == LV_FS_MODE_RD)
        fmode = "rb";

    // 如果path开头是/则去除
    if (path[0] == '/' || path[0] == '\\')
        path++;
    std::string full = join_root(path);
    LV_LOG_INFO("LocalFS: open %s, mode %s", full.c_str(), fmode);

    FILE* fp = fopen(full.c_str(), fmode);
    return fp;  // LVGL treats nullptr as error
}

static lv_fs_res_t localfs_close(lv_fs_drv_t* drv, void* file_p) {
    (void)drv;
    FILE* fp = static_cast<FILE*>(file_p);
    if (!fp)
        return LV_FS_RES_INV_PARAM;
    fclose(fp);
    LV_LOG_INFO("LocalFS: close");
    return LV_FS_RES_OK;
}

static lv_fs_res_t localfs_read(lv_fs_drv_t* drv,
                                void* file_p,
                                void* buf,
                                uint32_t btr,
                                uint32_t* br) {
    (void)drv;
    FILE* fp = static_cast<FILE*>(file_p);
    if (!fp)
        return LV_FS_RES_INV_PARAM;
    size_t r = fread(buf, 1, btr, fp);
    if (br)
        *br = (uint32_t)r;
    if (r == 0 && ferror(fp))
        return LV_FS_RES_FS_ERR;
    //  LV_LOG_INFO("LocalFS: expect read %d, real read %d", btr, r);
    return LV_FS_RES_OK;
}

static lv_fs_res_t localfs_write(lv_fs_drv_t* drv,
                                 void* file_p,
                                 const void* buf,
                                 uint32_t btw,
                                 uint32_t* bw) {
    (void)drv;
    FILE* fp = static_cast<FILE*>(file_p);
    if (!fp)
        return LV_FS_RES_INV_PARAM;
    size_t w = fwrite(buf, 1, btw, fp);
    if (bw)
        *bw = (uint32_t)w;
    if (w == 0 && ferror(fp))
        return LV_FS_RES_FS_ERR;
    return LV_FS_RES_OK;
}

static lv_fs_res_t localfs_seek(lv_fs_drv_t* drv,
                                void* file_p,
                                uint32_t pos,
                                lv_fs_whence_t whence) {
    (void)drv;
    FILE* fp = static_cast<FILE*>(file_p);
    if (!fp)
        return LV_FS_RES_INV_PARAM;
    int origin = SEEK_SET;
    switch (whence) {
        case LV_FS_SEEK_SET:
            origin = SEEK_SET;
            break;
        case LV_FS_SEEK_CUR:
            origin = SEEK_CUR;
            break;
        case LV_FS_SEEK_END:
            origin = SEEK_END;
            break;
        default:
            break;
    }
    if (fseek(fp, (long)pos, origin) != 0)
        return LV_FS_RES_FS_ERR;
    // LV_LOG_INFO("LocalFS: expect seek %d, real seek %d", pos, ftell(fp));
    return LV_FS_RES_OK;
}

static lv_fs_res_t localfs_tell(lv_fs_drv_t* drv, void* file_p, uint32_t* pos) {
    (void)drv;
    FILE* fp = static_cast<FILE*>(file_p);
    if (!fp || !pos)
        return LV_FS_RES_INV_PARAM;
    long p = ftell(fp);
    if (p < 0)
        return LV_FS_RES_FS_ERR;
    *pos = (uint32_t)p;
    return LV_FS_RES_OK;
}

#ifdef _WIN32
#include <windows.h>
struct WinDir {
    HANDLE h;
    WIN32_FIND_DATAA data;
    bool first;
};
static void* localfs_dir_open(lv_fs_drv_t* drv, const char* path) {
    (void)drv;
    std::string pattern = join_root(path);
    if (!pattern.empty() && (pattern.back() != '\\' && pattern.back() != '/'))
        pattern.push_back('\\');
    pattern += "*";
    WinDir* wd = new WinDir();
    wd->h = FindFirstFileA(pattern.c_str(), &wd->data);
    if (wd->h == INVALID_HANDLE_VALUE) {
        delete wd;
        return nullptr;
    }
    wd->first = true;
    return wd;
}
static lv_fs_res_t localfs_dir_read(lv_fs_drv_t* drv,
                                    void* dir_p,
                                    char* fn,
                                    uint32_t fn_max) {
    (void)drv;
    WinDir* wd = static_cast<WinDir*>(dir_p);
    if (!wd || !fn)
        return LV_FS_RES_INV_PARAM;
    WIN32_FIND_DATAA data;
    BOOL ok;
    if (wd->first) {
        data = wd->data;
        wd->first = false;
        ok = TRUE;
    } else {
        ok = FindNextFileA(wd->h, &data);
    }
    if (!ok) {
        fn[0] = '\0';
        return LV_FS_RES_OK;
    }
    // Safely copy with bounds: if fn_max==0, just return empty
    if (fn_max == 0) {
        return LV_FS_RES_OK;
    }
    size_t n = fn_max - 1;
    std::strncpy(fn, data.cFileName, n);
    fn[n] = '\0';
    return LV_FS_RES_OK;
}
static lv_fs_res_t localfs_dir_close(lv_fs_drv_t* drv, void* dir_p) {
    (void)drv;
    WinDir* wd = static_cast<WinDir*>(dir_p);
    if (!wd)
        return LV_FS_RES_INV_PARAM;
    FindClose(wd->h);
    delete wd;
    return LV_FS_RES_OK;
}
#else
#include <dirent.h>
struct PosixDir {
    DIR* d;
};
static void* localfs_dir_open(lv_fs_drv_t* drv, const char* path) {
    (void)drv;
    std::string full = join_root(path);
    DIR* d = opendir(full.c_str());
    if (!d)
        return nullptr;
    PosixDir* pd = new PosixDir();
    pd->d = d;
    return pd;
}
static lv_fs_res_t localfs_dir_read(lv_fs_drv_t* drv,
                                    void* dir_p,
                                    char* fn,
                                    uint32_t fn_max) {
    (void)drv;
    PosixDir* pd = static_cast<PosixDir*>(dir_p);
    if (!pd || !fn)
        return LV_FS_RES_INV_PARAM;
    struct dirent* ent = readdir(pd->d);
    if (!ent) {
        fn[0] = '\0';
        return LV_FS_RES_OK;
    }
    if (fn_max == 0) {
        return LV_FS_RES_OK;
    }
    size_t n = fn_max - 1;
    std::strncpy(fn, ent->d_name, n);
    fn[n] = '\0';
    return LV_FS_RES_OK;
}
static lv_fs_res_t localfs_dir_close(lv_fs_drv_t* drv, void* dir_p) {
    (void)drv;
    PosixDir* pd = static_cast<PosixDir*>(dir_p);
    if (!pd)
        return LV_FS_RES_INV_PARAM;
    closedir(pd->d);
    delete pd;
    return LV_FS_RES_OK;
}
#endif
}  // namespace

static bool localfs_ready(lv_fs_drv_t* drv) {
    (void)drv;
    return true;
}

void LvLocalFs::InitLVFS(std::string& letter) {
    static bool s_registered = false;
    if (s_registered)
        return;

    _letter = letter.empty() ? "S" : letter;

    lv_fs_drv_init(&s_drv);
    s_drv.letter = _letter[0];
    s_drv.open_cb = localfs_open;
    s_drv.close_cb = localfs_close;
    s_drv.read_cb = localfs_read;
    s_drv.write_cb = localfs_write;
    s_drv.seek_cb = localfs_seek;
    s_drv.tell_cb = localfs_tell;
    s_drv.dir_open_cb = localfs_dir_open;
    s_drv.dir_read_cb = localfs_dir_read;
    s_drv.dir_close_cb = localfs_dir_close;
    s_drv.ready_cb = localfs_ready;

    lv_fs_drv_register(&s_drv);
    s_registered = true;
    LV_LOG_USER("LocalFS: registered driver letter=%c, root=%s", s_drv.letter,
                LV_LOCALFS_ROOT_PATH);
}

bool LvLocalFs::deleteFile(const std::string& filepath) {
    // 传入的路径具有前缀 S:，需要去掉“S:”前缀
    std::string remove_str = _letter + ":";
    size_t pos = filepath.find(remove_str);
    std::string rel_path =
        (pos == 0) ? filepath.substr(remove_str.length()) : filepath;

    std::string fullpath = join_root(rel_path.c_str());
    return remove(fullpath.c_str()) == 0;
}
