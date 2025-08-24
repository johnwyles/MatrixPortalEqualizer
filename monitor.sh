#!/bin/bash

# monitor.sh - Serial Monitor for Matrix Portal M4
# Usage: ./monitor.sh [--port PORT] [--baud BAUD]

set -e  # Exit on any error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# Configuration
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ARDUINO_CLI="$PROJECT_DIR/bin/arduino-cli"
DEFAULT_BAUD_RATE=115200

# Default options
TARGET_PORT=""
BAUD_RATE=$DEFAULT_BAUD_RATE

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        --port|-p)
            TARGET_PORT="$2"
            shift 2
            ;;
        --baud|-b)
            BAUD_RATE="$2"
            shift 2
            ;;
        --help|-h)
            echo "Usage: $0 [options]"
            echo "Options:"
            echo "  --port, -p PORT  Specify target port (auto-detect if not provided)"
            echo "  --baud, -b BAUD  Set baud rate (default: $DEFAULT_BAUD_RATE)"
            echo "  --help, -h       Show this help message"
            echo ""
            echo "Examples:"
            echo "  ./monitor.sh                    # Auto-detect port, use default baud"
            echo "  ./monitor.sh -p /dev/ttyACM0    # Specific port"
            echo "  ./monitor.sh -b 9600            # Custom baud rate"
            echo ""
            echo "Press Ctrl+C to exit the monitor"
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
    echo -e "${BLUE}[MONITOR]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[MONITOR]${NC} ✅ $1"
}

print_error() {
    echo -e "${RED}[MONITOR]${NC} ❌ $1"
}

print_info() {
    echo -e "${CYAN}[MONITOR]${NC} ℹ️  $1"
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

# Function to list available ports
list_ports() {
    print_info "Available serial ports:"
    "$ARDUINO_CLI" board list 2>/dev/null || {
        # Fallback if arduino-cli board list fails
        for port in /dev/tty*; do
            if [[ -e "$port" && "$port" =~ (ACM|USB) ]]; then
                echo "  $port"
            fi
        done
    }
}

# Main execution
main() {
    cd "$PROJECT_DIR"
    
    print_status "Matrix Portal M4 Serial Monitor"
    print_status "==============================="
    
    # Check if arduino-cli exists
    if [[ ! -f "$ARDUINO_CLI" ]]; then
        print_error "Arduino CLI not found at $ARDUINO_CLI"
        print_status "Please run the compilation setup first"
        exit 1
    fi
    
    # Make sure arduino-cli is in PATH
    export PATH="$PROJECT_DIR/bin:$PATH"
    
    # Detect port
    PORT=$(detect_matrix_portal)
    
    if [[ -z "$PORT" ]]; then
        print_error "Matrix Portal M4 not detected"
        print_status "Available options:"
        list_ports
        print_status ""
        print_status "Please specify port manually: ./monitor.sh --port /dev/ttyACM0"
        exit 1
    fi
    
    print_success "Matrix Portal M4 detected on $PORT"
    print_info "Baud rate: $BAUD_RATE"
    print_info "Press Ctrl+C to exit monitor"
    print_status "==============================="
    
    # Add a small delay to ensure port is ready
    sleep 1
    
    # Start serial monitor with error handling
    arduino-cli monitor -p "$PORT" -c baudrate="$BAUD_RATE" || {
        exit_code=$?
        print_error "Serial monitor failed (exit code: $exit_code)"
        print_status "Possible solutions:"
        print_status "  1. Check that the device is connected"
        print_status "  2. Try a different port: ./monitor.sh --port /dev/ttyACM0"
        print_status "  3. Check if another program is using the port"
        print_status "  4. Try different baud rate: ./monitor.sh --baud 9600"
        exit 1
    }
}

# Trap Ctrl+C for clean exit
trap 'echo -e "\n${GREEN}[MONITOR]${NC} Serial monitor stopped"; exit 0' INT

# Run main function
main "$@"