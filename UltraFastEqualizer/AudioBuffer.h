/**
 * @file AudioBuffer.h
 * @brief Ring buffer implementation for audio streaming
 * 
 * Provides a thread-safe ring buffer for continuous audio streaming
 * from USB to the audio processing pipeline.
 */

#ifndef AUDIO_BUFFER_H
#define AUDIO_BUFFER_H

#include <stdint.h>
#include <stddef.h>
#include "Config.h"

/**
 * @class AudioBuffer
 * @brief Lock-free ring buffer for audio data
 * 
 * Implements a ring buffer optimized for real-time audio streaming.
 * Uses power-of-2 size for efficient modulo operations.
 */
class AudioBuffer {
public:
    /**
     * @brief Constructor
     */
    AudioBuffer();
    
    /**
     * @brief Destructor
     */
    ~AudioBuffer();
    
    /**
     * @brief Initialize the audio buffer
     * @return true if initialization successful
     */
    bool begin();
    
    /**
     * @brief Write audio samples to the buffer
     * @param data Pointer to audio data
     * @param samples Number of samples to write
     * @return Number of samples actually written
     */
    size_t write(const int16_t* data, size_t samples);
    
    /**
     * @brief Read audio samples from the buffer
     * @param data Pointer to destination buffer
     * @param samples Number of samples to read
     * @return Number of samples actually read
     */
    size_t read(int16_t* data, size_t samples);
    
    /**
     * @brief Peek at audio samples without removing them
     * @param data Pointer to destination buffer
     * @param samples Number of samples to peek
     * @return Number of samples actually copied
     */
    size_t peek(int16_t* data, size_t samples) const;
    
    /**
     * @brief Get number of samples available for reading
     * @return Number of samples in buffer
     */
    size_t available() const;
    
    /**
     * @brief Get free space in buffer
     * @return Number of samples that can be written
     */
    size_t free() const;
    
    /**
     * @brief Check if buffer is full
     * @return true if buffer is full
     */
    bool isFull() const;
    
    /**
     * @brief Check if buffer is empty
     * @return true if buffer is empty
     */
    bool isEmpty() const;
    
    /**
     * @brief Clear all data from buffer
     */
    void clear();
    
    /**
     * @brief Get buffer fill percentage
     * @return Fill percentage (0-100)
     */
    uint8_t getFillLevel() const;
    
    /**
     * @brief Skip samples without reading
     * @param samples Number of samples to skip
     * @return Number of samples actually skipped
     */
    size_t skip(size_t samples);
    
    // ========================================================================
    // Statistics and Debugging
    // ========================================================================
    
    /**
     * @brief Get total samples written since last reset
     * @return Total samples written
     */
    uint32_t getTotalWritten() const { return _totalWritten; }
    
    /**
     * @brief Get total samples read since last reset
     * @return Total samples read
     */
    uint32_t getTotalRead() const { return _totalRead; }
    
    /**
     * @brief Get number of buffer underruns
     * @return Underrun count
     */
    uint32_t getUnderrunCount() const { return _underrunCount; }
    
    /**
     * @brief Get number of buffer overruns
     * @return Overrun count
     */
    uint32_t getOverrunCount() const { return _overrunCount; }
    
    /**
     * @brief Reset statistics counters
     */
    void resetStats();
    
    /**
     * @brief Get current read position
     * @return Read index
     */
    size_t getReadPos() const { return _readIndex; }
    
    /**
     * @brief Get current write position
     * @return Write index
     */
    size_t getWritePos() const { return _writeIndex; }

private:
    // Buffer storage
    int16_t* _buffer;                  // Audio sample buffer
    static const size_t BUFFER_SIZE = AUDIO_RING_BUFFER_SIZE;  // Must be power of 2
    static const size_t BUFFER_MASK = BUFFER_SIZE - 1;         // For fast modulo
    
    // Ring buffer indices (volatile for ISR safety)
    volatile size_t _writeIndex;       // Write position
    volatile size_t _readIndex;        // Read position
    
    // Statistics
    volatile uint32_t _totalWritten;   // Total samples written
    volatile uint32_t _totalRead;      // Total samples read
    volatile uint32_t _underrunCount;  // Buffer underrun counter
    volatile uint32_t _overrunCount;   // Buffer overrun counter
    
    // Helper functions
    size_t _increment(size_t index, size_t count) const;
    size_t _available(size_t writeIdx, size_t readIdx) const;
    size_t _free(size_t writeIdx, size_t readIdx) const;
};

/**
 * @class DoubleBuffer
 * @brief Double buffering implementation for glitch-free audio
 * 
 * Provides two buffers that can be swapped atomically for
 * continuous audio processing without glitches.
 */
class DoubleBuffer {
public:
    /**
     * @brief Constructor
     */
    DoubleBuffer();
    
    /**
     * @brief Initialize double buffer
     * @param bufferSize Size of each buffer in samples
     * @return true if initialization successful
     */
    bool begin(size_t bufferSize = AUDIO_BUFFER_SIZE);
    
    /**
     * @brief Get the current write buffer
     * @return Pointer to write buffer
     */
    int16_t* getWriteBuffer();
    
    /**
     * @brief Get the current read buffer
     * @return Pointer to read buffer
     */
    const int16_t* getReadBuffer() const;
    
    /**
     * @brief Swap read and write buffers
     */
    void swap();
    
    /**
     * @brief Check if write buffer is ready
     * @return true if write buffer has data
     */
    bool isWriteReady() const { return _writeReady; }
    
    /**
     * @brief Check if read buffer is ready
     * @return true if read buffer has data
     */
    bool isReadReady() const { return _readReady; }
    
    /**
     * @brief Mark write buffer as ready
     */
    void setWriteReady() { _writeReady = true; }
    
    /**
     * @brief Mark read buffer as consumed
     */
    void setReadConsumed() { _readReady = false; }
    
    /**
     * @brief Get buffer size
     * @return Size in samples
     */
    size_t getSize() const { return _bufferSize; }
    
    /**
     * @brief Clear both buffers
     */
    void clear();

private:
    int16_t* _buffer1;                 // First buffer
    int16_t* _buffer2;                 // Second buffer
    int16_t* _writePtr;                // Current write buffer
    int16_t* _readPtr;                 // Current read buffer
    size_t _bufferSize;                // Size of each buffer
    volatile bool _writeReady;         // Write buffer has data
    volatile bool _readReady;          // Read buffer has data
};

/**
 * @class AudioQueue
 * @brief Simple FIFO queue for audio frame management
 * 
 * Manages fixed-size audio frames for processing pipeline.
 */
class AudioQueue {
public:
    static const size_t MAX_FRAMES = 8;
    static const size_t FRAME_SIZE = AUDIO_BUFFER_SIZE;
    
    /**
     * @brief Constructor
     */
    AudioQueue();
    
    /**
     * @brief Push a frame to the queue
     * @param frame Audio frame data
     * @return true if successful
     */
    bool push(const int16_t* frame);
    
    /**
     * @brief Pop a frame from the queue
     * @param frame Destination for audio frame
     * @return true if successful
     */
    bool pop(int16_t* frame);
    
    /**
     * @brief Get number of frames in queue
     * @return Frame count
     */
    size_t count() const;
    
    /**
     * @brief Check if queue is empty
     * @return true if empty
     */
    bool isEmpty() const;
    
    /**
     * @brief Check if queue is full
     * @return true if full
     */
    bool isFull() const;
    
    /**
     * @brief Clear the queue
     */
    void clear();

private:
    int16_t _frames[MAX_FRAMES][FRAME_SIZE];
    volatile uint8_t _head;
    volatile uint8_t _tail;
    volatile uint8_t _count;
};

#endif // AUDIO_BUFFER_H