# Claude Flow Commands for Matrix Portal M4 USB Audio Spectrum Analyzer

## Master Coordinator Command

This is the main command to launch the coordinated agent system:

```bash
claude-flow "You are the master coordinator for the Matrix Portal M4 USB Audio Spectrum Analyzer project. 

Read the PROJECT_SPEC.md and AGENTS.md files in the current directory to understand the complete project requirements and agent architecture.

Your tasks:
1. Use the Task tool to spawn 7 specialized agents according to the phases defined in AGENTS.md
2. Ensure each agent receives the full PROJECT_SPEC.md content and their specific section from AGENTS.md
3. Coordinate the agents in this order:
   - Phase 1: Spawn Agents 1, 2, 6, and 7 (Foundation)
   - Phase 2: After Phase 1 completes, spawn Agent 3 (Audio Pipeline)
   - Phase 3: After Phase 2 completes, spawn Agent 4 (Basic Visualizations)
   - Phase 4: After Phase 3 completes, spawn Agent 5 (Advanced Visualizations)
4. Monitor progress and ensure proper integration between components
5. Report completion status for each phase

Start by reading both specification files, then begin Phase 1."
```

## Individual Agent Commands

If you prefer to run agents individually or need to restart a specific agent:

### Agent 1: USB Audio Infrastructure
```bash
claude-flow "Read PROJECT_SPEC.md and the Agent 1 section of AGENTS.md. Implement the USB Audio Infrastructure for the Matrix Portal M4 project. Create USBAudio.h/cpp, USBDescriptors.h, and AudioBuffer.h/cpp. The device must enumerate as 'Matrix Portal Visualizer' headphones with 16-bit, 44.1kHz stereo support using TinyUSB for SAMD51."
```

### Agent 2: Display & Hardware Control
```bash
claude-flow "Read PROJECT_SPEC.md and the Agent 2 section of AGENTS.md. Implement Display & Hardware Control for the Matrix Portal M4 project. Create Display.h/cpp with auto-orientation detection, ButtonHandler.h/cpp for UP/DOWN buttons with debouncing, and NeoPixel.h/cpp for audio-reactive feedback. Support per-pixel brightness for depth effects."
```

### Agent 3: Audio Processing & DSP
```bash
claude-flow "Read PROJECT_SPEC.md and the Agent 3 section of AGENTS.md. Implement the Audio Processing & DSP pipeline. Create AudioProcessor.h/cpp, FFTProcessor.h/cpp using CMSIS-DSP with 512-point FFT and Hamming window, and BeatDetector.h/cpp. Map frequencies logarithmically from 20Hz-20kHz."
```

### Agent 4: Basic Visualizations
```bash
claude-flow "Read PROJECT_SPEC.md and the Agent 4 section of AGENTS.md. Implement basic visualization modes. Create the base Visualizations class and implement SpectrumBars with 6 gravity fall speeds, Waveform oscilloscope, VUMeter, and Waterfall spectrogram. Include Physics.h/cpp for bar physics. Make all visualizations orientation-aware."
```

### Agent 5: Advanced Fractal Visualizations
```bash
claude-flow "Read PROJECT_SPEC.md and the Agent 5 section of AGENTS.md. Implement advanced fractal visualizations: PlasmaVortex with audio-reactive vortex, LorenzAttractor with 3D projection, ReactionDiffusion Gray-Scott system, JuliaSet fractal explorer, ParticleFlow with Perlin noise, and MatrixRain. Use per-pixel brightness for depth effects as described in the specifications."
```

### Agent 6: Configuration & Settings
```bash
claude-flow "Read PROJECT_SPEC.md and the Agent 6 section of AGENTS.md. Create the configuration system with Config.h for compile-time constants, Settings.h/cpp for runtime settings with EEPROM persistence, settings.ini for user configuration, and a proper .gitignore for Arduino projects."
```

### Agent 7: Main Integration
```bash
claude-flow "Read PROJECT_SPEC.md and the Agent 7 section of AGENTS.md. Create the main MatrixPortalEqualizer.ino sketch that initializes all subsystems, coordinates the audio→processing→visualization pipeline, handles mode switching with the UP button, fall speed with DOWN button, and maintains 60+ FPS. Also create comprehensive README.md documentation and MIT LICENSE file."
```

## Quick Start Commands

### Option 1: Full Automated Build
```bash
# Run the master coordinator to build everything
cd /home/jwyles/code/MatrixPortalEqualizer
claude-flow < CLAUDE_FLOW_COMMANDS.md
```

### Option 2: Phase-by-Phase Build
```bash
# Phase 1: Foundation
claude-flow "Read PROJECT_SPEC.md and AGENTS.md. Execute Phase 1 by implementing Agents 1, 2, 6, and 7 as specified."

# Phase 2: Audio Pipeline (after Phase 1 completes)
claude-flow "Read PROJECT_SPEC.md and AGENTS.md. Execute Phase 2 by implementing Agent 3 (Audio Processing & DSP)."

# Phase 3: Basic Visualizations (after Phase 2 completes)
claude-flow "Read PROJECT_SPEC.md and AGENTS.md. Execute Phase 3 by implementing Agent 4 (Basic Visualizations)."

# Phase 4: Advanced Effects (after Phase 3 completes)
claude-flow "Read PROJECT_SPEC.md and AGENTS.md. Execute Phase 4 by implementing Agent 5 (Advanced Fractal Visualizations)."
```

### Option 3: Test-Driven Approach
```bash
# Start with minimal USB enumeration test
claude-flow "Read PROJECT_SPEC.md. Create a minimal Arduino sketch that just tests USB enumeration as audio device using TinyUSB on Matrix Portal M4."

# Add display test
claude-flow "Read PROJECT_SPEC.md. Add LED matrix initialization and test pattern to the existing sketch."

# Continue building incrementally...
```

## Debugging Commands

### Check USB Enumeration
```bash
claude-flow "Debug why the Matrix Portal M4 is not enumerating as a USB audio device. Check USBDescriptors.h and TinyUSB configuration."
```

### Fix Performance Issues
```bash
claude-flow "Profile the MatrixPortalEqualizer code and optimize for 60+ FPS. Focus on FFT processing and display refresh bottlenecks."
```

### Test Specific Visualization
```bash
claude-flow "Test and debug the PlasmaVortex visualization. Ensure audio reactivity and per-pixel brightness are working correctly."
```

## Notes

1. **Working Directory**: Always run these commands from `/home/jwyles/code/MatrixPortalEqualizer/`

2. **Specification Files**: The commands assume PROJECT_SPEC.md and AGENTS.md exist in the current directory

3. **Dependencies**: Agents should be run in the phase order specified to ensure dependencies are met

4. **Context Preservation**: Each agent command includes instructions to read the specification files to maintain full context

5. **Incremental Development**: You can run agents individually if you need to fix or enhance specific components

6. **Testing**: After each phase, test the implementation before proceeding to the next phase