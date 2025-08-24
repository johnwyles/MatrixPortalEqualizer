#!/bin/bash

# sync.sh - Compile, Upload, and Clean for Matrix Portal M4
# Usage: ./sync.sh [--monitor] [--port PORT]

set -e  # Exit on any error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ARDUINO_CLI="$PROJECT_DIR/bin/arduino-cli"
FQBN="adafruit:samd:adafruit_matrixportal_m4"
SKETCH="MatrixPortalEqualizer.ino"
BAUD_RATE=115200

# Default options
MONITOR_AFTER=false
TARGET_PORT=""

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        --monitor|-m)
            MONITOR_AFTER=true
            shift
            ;;
        --port|-p)
            TARGET_PORT="$2"
            shift 2
            ;;
        --help|-h)
            echo "Usage: $0 [options]"
            echo "Options:"
            echo "  --monitor, -m    Start serial monitor after upload"
            echo "  --port, -p PORT  Specify target port (auto-detect if not provided)"
            echo "  --help, -h       Show this help message"
            exit 0
            ;;
        *)
            echo -e "${RED}Unknown option: $1${NC}"
            exit 1
            ;;
    esac
done

# Function to print status
print_status() {
    echo -e "${BLUE}[SYNC]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SYNC]${NC} ✅ $1"
}

print_error() {
    echo -e "${RED}[SYNC]${NC} ❌ $1"
}

print_warning() {
    echo -e "${YELLOW}[SYNC]${NC} ⚠️  $1"
}

# Function to detect Matrix Portal M4
detect_matrix_portal() {
    if [[ -n "$TARGET_PORT" ]]; then
        echo "$TARGET_PORT"
        return
    fi
    
    print_status "Detecting Matrix Portal M4..."
    
    # Try to find Matrix Portal M4
    local ports=$("$ARDUINO_CLI" board list 2>/dev/null | grep -E "(Matrix Portal|Adafruit)" | head -1 | awk '{print $1}')
    
    if [[ -n "$ports" ]]; then
        echo "$ports"
    else
        # Fallback to common serial ports
        for port in /dev/ttyACM* /dev/ttyUSB*; do
            if [[ -e "$port" ]]; then
                echo "$port"
                return
            fi
        done
        
        return 1
    fi
}

# Function to clean build artifacts
clean_build() {
    print_status "Cleaning build artifacts..."
    
    # Remove Arduino build cache
    rm -rf ~/.cache/arduino 2>/dev/null || true
    
    # Remove any temporary files in project
    find "$PROJECT_DIR" -name "*.tmp" -delete 2>/dev/null || true
    find "$PROJECT_DIR" -name "*.bak" -delete 2>/dev/null || true
    
    print_success "Build artifacts cleaned"
}

# Main execution
main() {
    cd "$PROJECT_DIR"
    
    print_status "Matrix Portal M4 Sync Script"
    print_status "=============================="
    
    # Check if arduino-cli exists
    if [[ ! -f "$ARDUINO_CLI" ]]; then
        print_error "Arduino CLI not found at $ARDUINO_CLI"
        print_status "Please run the compilation setup first"
        exit 1
    fi
    
    # Make sure arduino-cli is in PATH
    export PATH="$PROJECT_DIR/bin:$PATH"
    
    # Step 1: Compile
    print_status "Compiling $SKETCH..."
    
    if arduino-cli compile --fqbn "$FQBN" "$SKETCH"; then
        print_success "Compilation successful"
    else
        print_error "Compilation failed"
        exit 1
    fi
    
    # Step 2: Detect port
    PORT=$(detect_matrix_portal)
    
    if [[ -z "$PORT" ]]; then
        print_error "Matrix Portal M4 not detected"
        print_status "Please ensure:"
        print_status "  1. Matrix Portal M4 is connected via USB"
        print_status "  2. Device drivers are installed"
        print_status "  3. Try double-tapping the reset button"
        exit 1
    fi
    
    print_success "Matrix Portal M4 detected on $PORT"
    
    # Step 3: Upload
    print_status "Uploading to Matrix Portal M4..."
    
    # Try upload with timeout
    if timeout 60s arduino-cli upload --fqbn "$FQBN" -p "$PORT" "$SKETCH"; then
        print_success "Upload successful!"
    else
        exit_code=$?
        if [[ $exit_code -eq 124 ]]; then
            print_error "Upload timed out (60s)"
            print_status "Try double-tapping the reset button and run again"
        else
            print_error "Upload failed"
            print_status "Try putting the device in bootloader mode:"
            print_status "  1. Double-tap the reset button"
            print_status "  2. Run this script again immediately"
        fi
        exit 1
    fi
    
    # Step 4: Clean
    clean_build
    
    # Step 5: Optional serial monitor
    if [[ "$MONITOR_AFTER" == true ]]; then
        print_status "Starting serial monitor..."
        print_status "Press Ctrl+C to exit monitor"
        sleep 1
        
        # Start serial monitor
        arduino-cli monitor -p "$PORT" -c baudrate="$BAUD_RATE" || {
            print_warning "Serial monitor failed to start"
        }
    else
        print_success "Sync complete!"
        print_status "Use './sync.sh --monitor' to include serial monitoring"
        print_status "Or manually monitor with: arduino-cli monitor -p $PORT -c baudrate=$BAUD_RATE"
    fi
}

# Run main function
main "$@"