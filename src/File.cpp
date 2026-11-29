/*

  SD - a slightly more friendly wrapper for sdfatlib

  This library aims to expose a subset of SD card functionality
  in the form of a higher level "wrapper" object.

  License: GNU General Public License V3
          (Because sdfatlib is licensed with this.)

  (C) Copyright 2010 SparkFun Electronics

*/

#include <SD.h>

/* for debugging file open/close leaks
   uint8_t nfilecount=0;
*/

File::File(SdFile f, const char *n) {
  // oh man you are kidding me, new() doesn't exist? Ok we do it by hand!
  _file = (SharedSdFile *)malloc(sizeof(SharedSdFile));
  if (_file) {
    // memcpy, not assignment: the memory is raw, and this also copies the vptr
    memcpy((void *)static_cast<SdFile *>(_file), &f, sizeof(SdFile));
    _file->refs = 1;

    strncpy(_name, n, 12);
    _name[12] = 0;

    /* for debugging file open/close leaks
       nfilecount++;
       Serial.print("Created \"");
       Serial.print(n);
       Serial.print("\": ");
       Serial.println(nfilecount, DEC);
    */
  }
}

File::File(void) {
  _file = 0;
  _name[0] = 0;
  //Serial.print("Created empty file object");
}

File::File(const File &other) : Stream(other), _file(other._file) {
  if (_file) {
    _file->refs++;
  }
  memcpy(_name, other._name, sizeof(_name));
}

File &File::operator=(const File &other) {
  if (this != &other) {
    if (other._file) {
      other._file->refs++;
    }
    release();
    Stream::operator=(other);
    _file = other._file;
    memcpy(_name, other._name, sizeof(_name));
  }
  return *this;
}

File::~File() {
  release();
}

// drops this File's reference, closing and freeing the SdFile with the last one
void File::release() {
  if (_file) {
    if (--_file->refs == 0) {
      _file->close();
      free(_file);

      /* for debugging file open/close leaks
        nfilecount--;
        Serial.print("Deleted ");
        Serial.println(nfilecount, DEC);
      */
    }
    _file = 0;
  }
}

// returns a pointer to the file name
char *File::name(void) {
  return _name;
}

// a directory is a special type of file
bool File::isDirectory(void) {
  return (_file && _file->isDir());
}


size_t File::write(uint8_t val) {
  return write(&val, 1);
}

size_t File::write(const uint8_t *buf, size_t size) {
  size_t t;
  if (!_file) {
    setWriteError();
    return 0;
  }
  _file->clearWriteError();
  t = _file->write(buf, size);
  if (_file->getWriteError()) {
    setWriteError();
    return 0;
  }
  return t;
}

int File::availableForWrite() {
  if (_file) {
    return _file->availableForWrite();
  }
  return 0;
}

int File::peek() {
  if (! _file) {
    return 0;
  }

  int c = _file->read();
  if (c != -1) {
    _file->seekCur(-1);
  }
  return c;
}

int File::read() {
  if (_file) {
    return _file->read();
  }
  return -1;
}

// buffered read for more efficient, high speed reading
int File::read(void *buf, uint16_t nbyte) {
  if (_file) {
    return _file->read(buf, nbyte);
  }
  return 0;
}

int File::available() {
  // a copy may have been closed through another File
  if (! _file || ! _file->isOpen()) {
    return 0;
  }

  uint32_t n = size() - position();

  return n > 0X7FFF ? 0X7FFF : n;
}

void File::flush() {
  if (_file) {
    _file->sync();
  }
}

bool File::seek(uint32_t pos) {
  if (! _file) {
    return false;
  }

  return _file->seekSet(pos);
}

uint32_t File::position() {
  if (! _file) {
    return -1;
  }
  return _file->curPosition();
}

uint32_t File::size() {
  if (! _file) {
    return 0;
  }
  return _file->fileSize();
}

// closes the file for every copy of this File
void File::close() {
  if (_file) {
    _file->close();
    release();
  }
}

File::operator bool() {
  if (_file) {
    return  _file->isOpen();
  }
  return false;
}

