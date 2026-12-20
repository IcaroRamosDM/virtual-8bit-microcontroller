#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "binary_writer.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

// Write next to the destination. The old file stays intact even if the final
// buffered write fails during fclose.
#ifdef _WIN32
static bool file_identity(const char *path, BY_HANDLE_FILE_INFORMATION *info)
{
  HANDLE file = CreateFileA(path,
                            0,
                            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                            NULL,
                            OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL,
                            NULL);
  if (file == INVALID_HANDLE_VALUE)
  {
    return false;
  }
  const bool ok = GetFileInformationByHandle(file, info) != 0;
  CloseHandle(file);
  return ok;
}

static bool valid_destination(const char *source, const char *output)
{
  const DWORD attributes = GetFileAttributesA(output);
  if (attributes == INVALID_FILE_ATTRIBUTES)
  {
    return GetLastError() == ERROR_FILE_NOT_FOUND;
  }
  if (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))
  {
    return false;
  }
  BY_HANDLE_FILE_INFORMATION input_info, output_info;
  if (!file_identity(source, &input_info) || !file_identity(output, &output_info))
  {
    return false;
  }
  return input_info.dwVolumeSerialNumber != output_info.dwVolumeSerialNumber ||
         input_info.nFileIndexHigh != output_info.nFileIndexHigh ||
         input_info.nFileIndexLow != output_info.nFileIndexLow;
}

static FILE *open_temporary(char *name)
{
  if (_mktemp_s(name, strlen(name) + 1) != 0)
  {
    return NULL;
  }
  int fd = _open(name, _O_WRONLY | _O_BINARY | _O_CREAT | _O_EXCL, _S_IREAD | _S_IWRITE);
  if (fd < 0)
  {
    return NULL;
  }
  FILE *file = _fdopen(fd, "wb");
  if (!file)
  {
    _close(fd);
    remove(name);
  }
  return file;
}

static bool replace_file(const char *name, const char *output)
{
  if (MoveFileExA(name, output, MOVEFILE_REPLACE_EXISTING))
  {
    return true;
  }
  errno = EIO;
  return false;
}
#else
static bool valid_destination(const char *source, const char *output)
{
  struct stat input_info, output_info;
  if (stat(source, &input_info) != 0)
  {
    return false;
  }
  if (lstat(output, &output_info) != 0)
  {
    return errno == ENOENT;
  }
  return S_ISREG(output_info.st_mode) &&
         (input_info.st_dev != output_info.st_dev || input_info.st_ino != output_info.st_ino);
}

static FILE *open_temporary(char *name)
{
  int fd = mkstemp(name);
  if (fd < 0)
  {
    return NULL;
  }
  FILE *file = fdopen(fd, "wb");
  if (!file)
  {
    close(fd);
    remove(name);
  }
  return file;
}

static bool replace_file(const char *name, const char *output)
{
  struct stat info;
  if (lstat(output, &info) == 0 && chmod(name, info.st_mode & 0777) != 0)
  {
    return false;
  }
  return rename(name, output) == 0;
}
#endif

bool binary_writer_write(const char *source, const char *output, const uint8_t *bytes, size_t count)
{
  if (!source || !output || !*output || !bytes || count == 0)
  {
    fprintf(stderr, "vm8asm: provide a nonempty program and a distinct output path.\n");
    return false;
  }
  if (!valid_destination(source, output))
  {
    fprintf(stderr, "%s: choose a regular output file distinct from the source.\n", output);
    return false;
  }

  const char suffix[] = ".vm8-XXXXXX";
  const size_t length = strlen(output);
  char *name = malloc(length + sizeof suffix);
  if (!name)
  {
    fprintf(stderr, "vm8asm: could not allocate temporary file name.\n");
    return false;
  }
  memcpy(name, output, length);
  memcpy(name + length, suffix, sizeof suffix);

  FILE *file = open_temporary(name);
  bool success = false;
  if (file)
  {
    const bool written = fwrite(bytes, 1, count, file) == count;
    const bool closed = fclose(file) == 0;
    success = written && closed && replace_file(name, output);
    if (!success)
    {
      const int error = errno;
      remove(name);
      errno = error;
    }
  }
  if (!success)
  {
    fprintf(stderr, "%s: could not save binary: %s\n", output, strerror(errno));
  }
  free(name);
  return success;
}
