#ifndef SOFL_WIN32_DIRENT_H
#define SOFL_WIN32_DIRENT_H

/* Minimal POSIX <dirent.h> for MSVC, which ships none: opendir(), readdir()
 * and closedir() over FindFirstFileA()/FindNextFileA(). Only the members the
 * SoFl material palette scan (SoAnyMaterialList) uses are provided
 * (d_name). Used only when the compiler lacks <dirent.h>, see the
 * top-level CMakeLists.txt. */

#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* FLTK declares its own "struct dirent { char d_name[1]; }" with MSVC
 * (FL/platform_types.h, for fl_filename_list()). Include it first, then
 * call ours sofl_dirent: the code using struct dirent after this header
 * gets the one below, and FLTK keeps its own. */
#include <FL/platform_types.h>
#define dirent sofl_dirent

#ifndef S_ISREG
#define S_ISREG(m) (((m) & S_IFMT) == S_IFREG)
#endif
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & S_IFMT) == S_IFDIR)
#endif

struct dirent {
  char d_name[MAX_PATH];
};

typedef struct DIR {
  HANDLE handle;
  WIN32_FIND_DATAA data;
  int first;
  struct dirent entry;
} DIR;

static DIR *
opendir(const char * name)
{
  char pattern[MAX_PATH];
  DIR * dir;

  if (name == NULL || strlen(name) + 3 > MAX_PATH) return NULL;
  strcpy(pattern, name);
  strcat(pattern, "\\*");

  dir = (DIR *) malloc(sizeof(DIR));
  if (dir == NULL) return NULL;
  dir->handle = FindFirstFileA(pattern, &dir->data);
  if (dir->handle == INVALID_HANDLE_VALUE) {
    free(dir);
    return NULL;
  }
  dir->first = 1;
  return dir;
}

static struct dirent *
readdir(DIR * dir)
{
  if (dir->first) {
    dir->first = 0;
  }
  else if (!FindNextFileA(dir->handle, &dir->data)) {
    return NULL;
  }
  strcpy(dir->entry.d_name, dir->data.cFileName);
  return &dir->entry;
}

static int
closedir(DIR * dir)
{
  if (dir == NULL) return -1;
  FindClose(dir->handle);
  free(dir);
  return 0;
}

#endif /* SOFL_WIN32_DIRENT_H */
