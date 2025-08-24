/**
 * @file AudioBuffer.cpp
 * @brief Ring buffer implementation for audio streaming
 */

#include "AudioBuffer.h"
#include <string.h>
#include <Arduino.h>

// ============================================================================
// AudioBuffer Implementation
// ============================================================================

AudioBuffer::AudioBuffer() 
    : _buffer(nullptr)
    , _writeIndex(0)
    , _readIndex(0)
    , _totalWritten(0)
    , _totalRead(0)
    , _underrunCount(0)
    , _overrunCount(0) {
}

AudioBuffer::~AudioBuffer() {
    if (_buffer) {
        delete[] _buffer;
        _buffer = nullptr;
    }
}

bool AudioBuffer::begin() {
    // Allocate buffer
    _buffer = new int16_t[BUFFER_SIZE];
    if (!_buffer) {
        return false;
    }
    
    // Clear buffer and reset indices
    clear();
    return true;
}

size_t AudioBuffer::write(const int16_t* data, size_t samples) {
    if (!_buffer || !data) return 0;
    
    size_t writeIdx = _writeIndex;
    size_t readIdx = _readIndex;
    size_t freeSpace = _free(writeIdx, readIdx);
    
    // Limit write to available space
    size_t toWrite = min(samples, freeSpace);
    
    if (toWrite < samples) {
        _overrunCount++;
    }
    
    // Write data to buffer
    for (size_t i = 0; i < toWrite; i++) {
        _buffer[writeIdx] = data[i];
        writeIdx = (writeIdx + 1) & BUFFER_MASK;
    }
    
    // Update write index atomically
    _writeIndex = writeIdx;
    _totalWritten += toWrite;
    
    return toWrite;
}

size_t AudioBuffer::read(int16_t* data, size_t samples) {
    if (!_buffer || !data) return 0;
    
    size_t writeIdx = _writeIndex;
    size_t readIdx = _readIndex;
    size_t availableData = _available(writeIdx, readIdx);
    
    // Limit read to available data
    size_t toRead = min(samples, availableData);
    
    if (toRead < samples) {
        _underrunCount++;
    }
    
    // Read data from buffer
    for (size_t i = 0; i < toRead; i++) {
        data[i] = _buffer[readIdx];
        readIdx = (readIdx + 1) & BUFFER_MASK;
    }
    
    // Update read index atomically
    _readIndex = readIdx;
    _totalRead += toRead;
    
    return toRead;
}

size_t AudioBuffer::peek(int16_t* data, size_t samples) const {
    if (!_buffer || !data) return 0;
    
    size_t writeIdx = _writeIndex;
    size_t readIdx = _readIndex;
    size_t availableData = _available(writeIdx, readIdx);
    
    // Limit peek to available data
    size_t toPeek = min(samples, availableData);
    
    // Copy data without updating read index
    for (size_t i = 0; i < toPeek; i++) {
        data[i] = _buffer[readIdx];
        readIdx = (readIdx + 1) & BUFFER_MASK;
    }
    
    return toPeek;
}

size_t AudioBuffer::available() const {
    return _available(_writeIndex, _readIndex);
}

size_t AudioBuffer::free() const {
    return _free(_writeIndex, _readIndex);
}

bool AudioBuffer::isFull() const {
    return free() == 0;
}

bool AudioBuffer::isEmpty() const {
    return available() == 0;
}

void AudioBuffer::clear() {
    if (_buffer) {
        memset(_buffer, 0, BUFFER_SIZE * sizeof(int16_t));
    }
    _writeIndex = 0;
    _readIndex = 0;
}

uint8_t AudioBuffer::getFillLevel() const {
    size_t avail = available();
    return (uint8_t)((avail * 100) / BUFFER_SIZE);
}

size_t AudioBuffer::skip(size_t samples) {
    size_t writeIdx = _writeIndex;
    size_t readIdx = _readIndex;
    size_t availableData = _available(writeIdx, readIdx);
    
    size_t toSkip = min(samples, availableData);
    _readIndex = (_readIndex + toSkip) & BUFFER_MASK;
    _totalRead += toSkip;
    
    return toSkip;
}

void AudioBuffer::resetStats() {
    _totalWritten = 0;
    _totalRead = 0;
    _underrunCount = 0;
    _overrunCount = 0;
}

// Private helper functions

size_t AudioBuffer::_increment(size_t index, size_t count) const {
    return (index + count) & BUFFER_MASK;
}

size_t AudioBuffer::_available(size_t writeIdx, size_t readIdx) const {
    return (writeIdx - readIdx) & BUFFER_MASK;
}

size_t AudioBuffer::_free(size_t writeIdx, size_t readIdx) const {
    return BUFFER_SIZE - _available(writeIdx, readIdx) - 1;
}

// ============================================================================
// DoubleBuffer Implementation
// ============================================================================

DoubleBuffer::DoubleBuffer()
    : _buffer1(nullptr)
    , _buffer2(nullptr)
    , _writePtr(nullptr)
    , _readPtr(nullptr)
    , _bufferSize(0)
    , _writeReady(false)
    , _readReady(false) {
}

bool DoubleBuffer::begin(size_t bufferSize) {
    _bufferSize = bufferSize;
    
    // Allocate both buffers
    _buffer1 = new int16_t[bufferSize];
    _buffer2 = new int16_t[bufferSize];
    
    if (!_buffer1 || !_buffer2) {
        if (_buffer1) delete[] _buffer1;
        if (_buffer2) delete[] _buffer2;
        _buffer1 = nullptr;
        _buffer2 = nullptr;
        return false;
    }
    
    // Initialize pointers
    _writePtr = _buffer1;
    _readPtr = _buffer2;
    
    // Clear buffers
    clear();
    
    return true;
}

int16_t* DoubleBuffer::getWriteBuffer() {
    return _writePtr;
}

const int16_t* DoubleBuffer::getReadBuffer() const {
    return _readPtr;
}

void DoubleBuffer::swap() {
    // Atomic pointer swap
    int16_t* temp = _writePtr;
    _writePtr = _readPtr;
    _readPtr = temp;
    
    // Update ready flags
    _readReady = _writeReady;
    _writeReady = false;
}

void DoubleBuffer::clear() {
    if (_buffer1) {
        memset(_buffer1, 0, _bufferSize * sizeof(int16_t));
    }
    if (_buffer2) {
        memset(_buffer2, 0, _bufferSize * sizeof(int16_t));
    }
    _writeReady = false;
    _readReady = false;
}

// ============================================================================
// AudioQueue Implementation
// ============================================================================

AudioQueue::AudioQueue()
    : _head(0)
    , _tail(0)
    , _count(0) {
    clear();
}

bool AudioQueue::push(const int16_t* frame) {
    if (isFull() || !frame) {
        return false;
    }
    
    // Copy frame to queue
    memcpy(_frames[_tail], frame, FRAME_SIZE * sizeof(int16_t));
    
    // Update tail and count
    _tail = (_tail + 1) % MAX_FRAMES;
    _count++;
    
    return true;
}

bool AudioQueue::pop(int16_t* frame) {
    if (isEmpty() || !frame) {
        return false;
    }
    
    // Copy frame from queue
    memcpy(frame, _frames[_head], FRAME_SIZE * sizeof(int16_t));
    
    // Update head and count
    _head = (_head + 1) % MAX_FRAMES;
    _count--;
    
    return true;
}

size_t AudioQueue::count() const {
    return _count;
}

bool AudioQueue::isEmpty() const {
    return _count == 0;
}

bool AudioQueue::isFull() const {
    return _count >= MAX_FRAMES;
}

void AudioQueue::clear() {
    memset(_frames, 0, sizeof(_frames));
    _head = 0;
    _tail = 0;
    _count = 0;
}