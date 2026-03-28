# Image Processing Tool (C)

A robust command-line application for processing PGM (Portable Gray Map) images, featuring advanced algorithms for filtering, edge detection, and feature extraction.

## 🚀 Features

### 🖼️ Image Handling
- **Multi-Format Support:** Full support for PGM `P2` (ASCII) and `P5` (Binary) formats.
- **Dynamic Scaling:** 
  - **Zoom (2x, 3x):** Implemented using Nearest Neighbor Interpolation.
  - **Shrink (0.5x, 0.25x):** Implemented using Block Averaging.

### 🔍 Edge Detection Algorithms
- **Sobel & Prewitt:** Gradient-based edge detection.
- **Canny Edge Detection:** A multi-stage pipeline including:
  - Gaussian Blur (Noise Reduction)
  - Gradient & Direction Calculation
  - Non-Maximum Suppression (Thinning)
  - Hysteresis Thresholding (Edge Linking)

### 🧪 Filters & Feature Extraction
- **Smoothing Filters:** 3x3 Average (Mean) and Median filters for noise reduction.
- **Local Binary Patterns (LBP):** Texture descriptor for feature extraction.

## 🛠️ Technical Stack
- **Language:** C (C23 Standard)
- **Build System:** CMake (3.10+)
- **Libraries:** Standard C libraries (`math.h`, `stdio.h`, etc.)

## 📥 Getting Started

### Prerequisites
- A C compiler (GCC, Clang, or MSVC)
- CMake installed on your system

### Build Instructions
1. Clone the repository:
   ```bash
   git clone <your-repo-link>
   cd Project1
   ```
2. Create a build directory and compile:
   ```bash
   mkdir build && cd build
   cmake ..
   make
   ```
3. Run the executable:
   ```bash
   ./untitled
   ```

## 🖥️ Usage
Upon running, the application provides an interactive menu:
1. **Load Image:** Provide the absolute path to your `.pgm` file.
2. **Apply Operations:** Choose from scaling, filtering, or edge detection.
3. **Save Results:** Export your processed image back to PGM format.

## 📄 License
This project is for educational purposes. Feel free to use and modify!
