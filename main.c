// Emir Enes Akalın
// 220201003

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Define M_PI if it is not already defined (Common in some C standards like C99/MSVC)
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ==========================================
// PROTOTYPES
// ==========================================

// Canny Helper Function Prototypes
// These functions are specific to the Canny Edge Detection algorithm steps
void applyGaussianFilter();
void nonMaxSuppression(int **magnitude, double **direction, int **output);
void hysteresisThresholding(int **nmsPixels, int lowThresh, int highThresh);

// ==========================================
// DATA STRUCTURES
// ==========================================

// Structure to store image data
// This keeps all image-related properties in a single object
typedef struct {
    int width;      // Number of columns
    int height;     // Number of rows
    int maxGray;    // Maximum pixel value (usually 255)
    int **pixels;   // 2D array pointer to store pixel data
    int isLoaded;   // Flag to check if an image is currently in memory (1 = yes, 0 = no)
} Image;

// Global image variable used throughout the program
Image currentImage = {0, 0, 0, NULL, 0};

// General Function prototypes
void displayMenu();
void loadImage();
void zoomShrinkImage();
void applyFilters();
void edgeDetection();
void computeLBP();
void saveImage();
void freeImage(Image *img);
int** allocateMatrix(int rows, int cols);
void freeMatrix(int **matrix, int rows);
void applyAverageFilter();
void applyMedianFilter();
void applySobelFilter();
void applyPrewittFilter();
void applyCannyFilter();
int compare(const void *a, const void *b); // Helper for qsort

// ==========================================
// MAIN PROGRAM
// ==========================================

int main() {
    int choice;

    printf("=== Image Processing Application ===\n");
    printf("Supports PGM (P2, P5) format images\n\n");

    // Infinite loop for the menu system
    while (1) {
        displayMenu();
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                loadImage();
                break;
            case 2:
                zoomShrinkImage();
                break;
            case 3:
                applyFilters(); // Smoothing filters (Average/Median)
                break;
            case 4:
                edgeDetection(); // Sobel, Prewitt, Canny
                break;
            case 5:
                computeLBP(); // Feature extraction
                break;
            case 6:
                saveImage();
                break;
            case 0:
                printf("Exiting program...\n");
                freeImage(&currentImage); // Clean up memory before exiting
                return 0;
            default:
                printf("Invalid choice! Please try again.\n");
        }
        printf("\n");
    }

    return 0;
}

void displayMenu() {
    printf("\n========== MENU ==========\n");
    printf("1 - Load Image\n");
    printf("2 - Zoom/Shrink Image\n");
    printf("3 - Apply Filter\n");
    printf("4 - Edge Detection\n");
    printf("5 - Compute LBP\n");
    printf("6 - Save Image\n");
    printf("0 - Exit\n");
    printf("==========================\n");
}

// ==========================================
// MEMORY MANAGEMENT
// ==========================================

// Allocates a 2D integer array dynamically
int** allocateMatrix(int rows, int cols) {
    // 1. Allocate array of pointers (rows)
    int **matrix = (int **)malloc(rows * sizeof(int *));
    if (matrix == NULL) {
        printf("Memory allocation failed!\n");
        return NULL;
    }

    // 2. Allocate integer array for each row
    for (int i = 0; i < rows; i++) {
        matrix[i] = (int *)malloc(cols * sizeof(int));
        if (matrix[i] == NULL) {
            printf("Memory allocation failed!\n");
            // If allocation fails, free previously allocated rows to prevent memory leaks
            for (int j = 0; j < i; j++) {
                free(matrix[j]);
            }
            free(matrix);
            return NULL;
        }
    }
    return matrix;
}

// Frees the dynamically allocated 2D array
void freeMatrix(int **matrix, int rows) {
    if (matrix != NULL) {
        for (int i = 0; i < rows; i++) {
            if (matrix[i] != NULL) {
                free(matrix[i]); // Free each row
            }
        }
        free(matrix); // Free the row pointers
    }
}

// Resets the Image structure and frees pixel memory
void freeImage(Image *img) {
    if (img->pixels != NULL) {
        freeMatrix(img->pixels, img->height);
        img->pixels = NULL;
    }
    img->isLoaded = 0;
}

// ==========================================
// FILE I/O (LOAD & SAVE)
// ==========================================

void loadImage() {
    char filename[256];
    FILE *file;
    char magic[3]; // Buffer for PGM magic number (P2 or P5)

    printf("Enter the PGM image file absolute path: ");
    scanf("%s", filename);

    file = fopen(filename, "rb");  // Open in Binary mode (rb) is safer for both P2 and P5
    if (file == NULL) {
        printf("Error: Cannot open file '%s'\n", filename);
        return;
    }

    // Read magic number (First two bytes)
    fscanf(file, "%s", magic);
    if (strcmp(magic, "P2") != 0 && strcmp(magic, "P5") != 0) {
        printf("Error: Only P2 (ASCII) and P5 (Binary) PGM formats are supported.\n");
        fclose(file);
        return;
    }

    // Skip Comments: PGM files allow comments starting with '#'
    char ch = getc(file);
    while (ch == '#' || ch == '\n' || ch == ' ' || ch == '\t' || ch == '\r') {
        if (ch == '#') {
            // If hash is found, consume the rest of the line
            while (getc(file) != '\n');
        }
        ch = getc(file);
    }
    ungetc(ch, file); // Put the last character back (it's part of the width)

    // Free existing image if user loads a new one without restarting
    if (currentImage.isLoaded) {
        freeImage(&currentImage);
    }

    // Read Header Info
    fscanf(file, "%d %d", &currentImage.width, &currentImage.height);
    fscanf(file, "%d", &currentImage.maxGray);

    // Skip the single whitespace/newline character after maxGray before pixel data starts
    fgetc(file);

    // Allocate memory for the new image
    currentImage.pixels = allocateMatrix(currentImage.height, currentImage.width);
    if (currentImage.pixels == NULL) {
        fclose(file);
        return;
    }

    // Read pixel values based on format type
    if (strcmp(magic, "P5") == 0) {
        // P5: Binary format (1 byte per pixel)
        printf("Loading P5 (binary) format...\n");
        for (int i = 0; i < currentImage.height; i++) {
            for (int j = 0; j < currentImage.width; j++) {
                unsigned char pixel;
                fread(&pixel, sizeof(unsigned char), 1, file);
                currentImage.pixels[i][j] = (int)pixel; // Cast byte to int
            }
        }
    } else {
        // P2: ASCII format (numbers represented as text)
        printf("Loading P2 (ASCII) format...\n");
        for (int i = 0; i < currentImage.height; i++) {
            for (int j = 0; j < currentImage.width; j++) {
                fscanf(file, "%d", &currentImage.pixels[i][j]);
            }
        }
    }

    fclose(file);
    currentImage.isLoaded = 1;

    printf("Image loaded successfully!\n");
    printf("Format: %s\n", magic);
    printf("Dimensions: %dx%d, Max Gray: %d\n",
           currentImage.width, currentImage.height, currentImage.maxGray);
}

void saveImage() {
    if (!currentImage.isLoaded) {
        printf("Error: No image loaded. Nothing to save.\n");
        return;
    }

    char filename[256];
    FILE *file;
    int format;

    printf("Select format:\n");
    printf("1 - P2 (ASCII - readable but large)\n");
    printf("2 - P5 (Binary - smaller, faster)\n");
    printf("Enter choice: ");
    scanf("%d", &format);

    printf("Enter output filename (e.g., output.pgm): ");
    scanf("%s", filename);

    file = fopen(filename, "wb"); // Open in write-binary mode
    if (file == NULL) {
        printf("Error: Cannot create file '%s'\n", filename);
        return;
    }

    if (format == 2) {
        // Write P5 Header
        fprintf(file, "P5\n");
        fprintf(file, "%d %d\n", currentImage.width, currentImage.height);
        fprintf(file, "%d\n", currentImage.maxGray);

        // Write P5 Data (Byte by Byte)
        for (int i = 0; i < currentImage.height; i++) {
            for (int j = 0; j < currentImage.width; j++) {
                unsigned char pixel = (unsigned char)currentImage.pixels[i][j];
                fwrite(&pixel, sizeof(unsigned char), 1, file);
            }
        }
        printf("Image saved in P5 (binary) format!\n");
    } else {
        // Write P2 Header
        fprintf(file, "P2\n");
        fprintf(file, "%d %d\n", currentImage.width, currentImage.height);
        fprintf(file, "%d\n", currentImage.maxGray);

        // Write P2 Data (Text numbers)
        // Note: PGM lines should ideally not exceed 70 characters
        int charCount = 0;
        for (int i = 0; i < currentImage.height; i++) {
            for (int j = 0; j < currentImage.width; j++) {
                char buffer[16];
                sprintf(buffer, "%d ", currentImage.pixels[i][j]);
                int len = strlen(buffer);

                // Insert newline if line gets too long
                if (charCount + len > 70) {
                    fprintf(file, "\n");
                    charCount = 0;
                }

                fprintf(file, "%s", buffer);
                charCount += len;
            }
        }
        fprintf(file, "\n");
        printf("Image saved in P2 (ASCII) format!\n");
    }

    fclose(file);
    printf("File: '%s'\n", filename);
    printf("Dimensions: %dx%d\n", currentImage.width, currentImage.height);
}

// ==========================================
// SCALING OPERATIONS
// ==========================================

void zoomShrinkImage() {
    if (!currentImage.isLoaded) {
        printf("Error: No image loaded. Please load an image first.\n");
        return;
    }

    int choice;
    printf("\n1 - Zoom 2x\n");
    printf("2 - Zoom 3x\n");
    printf("3 - Shrink 0.5x\n");
    printf("4 - Shrink 0.25x\n");
    printf("Enter choice: ");
    scanf("%d", &choice);

    int newWidth, newHeight;
    int **newPixels;

    if (choice == 1 || choice == 2) {
        // === ZOOMING (Upscaling) ===
        // Method: Nearest Neighbor Interpolation
        // We replicate pixels to fill the larger grid.
        int factor = (choice == 1) ? 2 : 3;
        newWidth = currentImage.width * factor;
        newHeight = currentImage.height * factor;

        newPixels = allocateMatrix(newHeight, newWidth);
        if (newPixels == NULL) return;

        for (int i = 0; i < newHeight; i++) {
            for (int j = 0; j < newWidth; j++) {
                // Map new coordinate back to original coordinate
                int origI = i / factor;
                int origJ = j / factor;
                newPixels[i][j] = currentImage.pixels[origI][origJ];
            }
        }

        printf("Image zoomed %dx successfully!\n", factor);
    }
    else if (choice == 3 || choice == 4) {
        // === SHRINKING (Downscaling) ===
        // Method: Block Averaging
        // We take a block of pixels (e.g., 2x2) and average them to get 1 pixel.
        int factor = (choice == 3) ? 2 : 4;
        newWidth = currentImage.width / factor;
        newHeight = currentImage.height / factor;

        if (newWidth == 0 || newHeight == 0) {
            printf("Error: Image too small to shrink by this factor.\n");
            return;
        }

        newPixels = allocateMatrix(newHeight, newWidth);
        if (newPixels == NULL) return;

        for (int i = 0; i < newHeight; i++) {
            for (int j = 0; j < newWidth; j++) {
                int sum = 0;
                // Sum all pixels in the corresponding block of the original image
                for (int di = 0; di < factor; di++) {
                    for (int dj = 0; dj < factor; dj++) {
                        sum += currentImage.pixels[i * factor + di][j * factor + dj];
                    }
                }
                // Calculate average
                newPixels[i][j] = sum / (factor * factor);
            }
        }

        printf("Image shrunk %.2fx successfully!\n", 1.0 / factor);
    }
    else {
        printf("Invalid choice!\n");
        return;
    }

    // Swap old image data with new scaled data
    freeMatrix(currentImage.pixels, currentImage.height);
    currentImage.pixels = newPixels;
    currentImage.width = newWidth;
    currentImage.height = newHeight;
}

// ==========================================
// FILTER OPERATIONS
// ==========================================

void applyFilters() {
    if (!currentImage.isLoaded) {
        printf("Error: No image loaded. Please load an image first.\n");
        return;
    }

    int choice;
    printf("\n1 - Average Filter (3x3)\n");
    printf("2 - Median Filter (3x3)\n");
    printf("Enter choice: ");
    scanf("%d", &choice);

    switch (choice) {
        case 1:
            applyAverageFilter();
            break;
        case 2:
            applyMedianFilter();
            break;
        default:
            printf("Invalid choice!\n");
    }
}

// Applies a 3x3 Mean (Average) Filter
// Smooths the image but blurs edges.
void applyAverageFilter() {
    int **newPixels = allocateMatrix(currentImage.height, currentImage.width);
    if (newPixels == NULL) return;

    for (int i = 0; i < currentImage.height; i++) {
        for (int j = 0; j < currentImage.width; j++) {
            int sum = 0;
            int count = 0;

            // Iterate through 3x3 neighborhood centered at (i,j)
            for (int di = -1; di <= 1; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    int ni = i + di;
                    int nj = j + dj;

                    // Boundary Check: Ensure neighbor is inside image
                    if (ni >= 0 && ni < currentImage.height &&
                        nj >= 0 && nj < currentImage.width) {
                        sum += currentImage.pixels[ni][nj];
                        count++;
                    }
                }
            }

            newPixels[i][j] = sum / count;
        }
    }

    // Update global image
    freeMatrix(currentImage.pixels, currentImage.height);
    currentImage.pixels = newPixels;

    printf("Average filter applied successfully!\n");
}

// Helper function for qsort to sort integers
int compare(const void *a, const void *b) {
    return (*(int*)a - *(int*)b);
}

// Applies a 3x3 Median Filter
// Excellent for removing "Salt and Pepper" noise while preserving edges.
void applyMedianFilter() {
    int **newPixels = allocateMatrix(currentImage.height, currentImage.width);
    if (newPixels == NULL) return;

    for (int i = 0; i < currentImage.height; i++) {
        for (int j = 0; j < currentImage.width; j++) {
            int values[9]; // Array to store neighbors
            int count = 0;

            // Collect valid neighbors
            for (int di = -1; di <= 1; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    int ni = i + di;
                    int nj = j + dj;

                    if (ni >= 0 && ni < currentImage.height &&
                        nj >= 0 && nj < currentImage.width) {
                        values[count++] = currentImage.pixels[ni][nj];
                    }
                }
            }

            // Sort the array of pixel values
            qsort(values, count, sizeof(int), compare);
            
            // Pick the middle value (Median)
            newPixels[i][j] = values[count / 2];
        }
    }

    freeMatrix(currentImage.pixels, currentImage.height);
    currentImage.pixels = newPixels;

    printf("Median filter applied successfully!\n");
}

// ==========================================
// EDGE DETECTION
// ==========================================

void edgeDetection() {
    if (!currentImage.isLoaded) {
        printf("Error: No image loaded. Please load an image first.\n");
        return;
    }

    int choice;
    printf("\n1 - Sobel Edge Filter\n");
    printf("2 - Prewitt Edge Filter\n");
    printf("3 - Canny Edge Filter\n");
    printf("Enter choice: ");
    scanf("%d", &choice);

    switch (choice) {
        case 1:
            applySobelFilter();
            break;
        case 2:
            applyPrewittFilter();
            break;
        case 3:
            applyCannyFilter();
            break;
        default:
            printf("Invalid choice!\n");
    }
}

// Sobel Operator: Emphasizes central pixels in the mask for smoother results
void applySobelFilter() {
    int **newPixels = allocateMatrix(currentImage.height, currentImage.width);
    if (newPixels == NULL) return;

    // Sobel Kernels
    // Gx detects vertical edges, Gy detects horizontal edges
    int Gx[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
    int Gy[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};

    // Iterate image (skipping 1-pixel border to avoid boundary checks)
    for (int i = 1; i < currentImage.height - 1; i++) {
        for (int j = 1; j < currentImage.width - 1; j++) {
            int sumX = 0, sumY = 0;

            // Convolve kernels
            for (int di = -1; di <= 1; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    int pixel = currentImage.pixels[i + di][j + dj];
                    sumX += pixel * Gx[di + 1][dj + 1];
                    sumY += pixel * Gy[di + 1][dj + 1];
                }
            }

            // Calculate Gradient Magnitude: sqrt(Gx^2 + Gy^2)
            int magnitude = (int)sqrt(sumX * sumX + sumY * sumY);
            if (magnitude > 255) magnitude = 255; // Clamp to 255
            newPixels[i][j] = magnitude;
        }
    }

    // Set borders to black (0)
    for (int i = 0; i < currentImage.height; i++) {
        newPixels[i][0] = 0;
        newPixels[i][currentImage.width - 1] = 0;
    }
    for (int j = 0; j < currentImage.width; j++) {
        newPixels[0][j] = 0;
        newPixels[currentImage.height - 1][j] = 0;
    }

    freeMatrix(currentImage.pixels, currentImage.height);
    currentImage.pixels = newPixels;

    printf("Sobel edge filter applied successfully!\n");
}

// Prewitt Operator: Similar to Sobel but weights are all 1 or -1
void applyPrewittFilter() {
    int **newPixels = allocateMatrix(currentImage.height, currentImage.width);
    if (newPixels == NULL) return;

    // Prewitt Kernels
    int Gx[3][3] = {{-1, 0, 1}, {-1, 0, 1}, {-1, 0, 1}};
    int Gy[3][3] = {{-1, -1, -1}, {0, 0, 0}, {1, 1, 1}};

    for (int i = 1; i < currentImage.height - 1; i++) {
        for (int j = 1; j < currentImage.width - 1; j++) {
            int sumX = 0, sumY = 0;

            // Convolution
            for (int di = -1; di <= 1; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    int pixel = currentImage.pixels[i + di][j + dj];
                    sumX += pixel * Gx[di + 1][dj + 1];
                    sumY += pixel * Gy[di + 1][dj + 1];
                }
            }

            // Gradient Magnitude
            int magnitude = (int)sqrt(sumX * sumX + sumY * sumY);
            if (magnitude > 255) magnitude = 255;
            newPixels[i][j] = magnitude;
        }
    }

    // Handle borders
    for (int i = 0; i < currentImage.height; i++) {
        newPixels[i][0] = 0;
        newPixels[i][currentImage.width - 1] = 0;
    }
    for (int j = 0; j < currentImage.width; j++) {
        newPixels[0][j] = 0;
        newPixels[currentImage.height - 1][j] = 0;
    }

    freeMatrix(currentImage.pixels, currentImage.height);
    currentImage.pixels = newPixels;

    printf("Prewitt edge filter applied successfully!\n");
}

// ==========================================
// CANNY EDGE DETECTION CONTROLLER
// ==========================================
// Canny is a multi-stage algorithm:
// 1. Noise Reduction (Gaussian)
// 2. Gradient Calculation (Sobel)
// 3. Non-Maximum Suppression (Thinning)
// 4. Hysteresis Thresholding (Linking)

void applyCannyFilter() {
    if (!currentImage.isLoaded) {
        printf("Error: No image loaded!\n");
        return;
    }

    printf("Running Canny Edge Detection...\n");

    // --- STEP 1: GAUSSIAN BLUR ---
    // Smooth the image to remove noise, otherwise noise acts as edges.
    applyGaussianFilter();
    printf("[1/4] Gaussian Blur applied.\n");

    int rows = currentImage.height;
    int cols = currentImage.width;

    // --- Memory Allocation for Intermediate Steps ---
    int **magnitude = allocateMatrix(rows, cols); // Stores gradient strength
    int **nmsImage = allocateMatrix(rows, cols);  // Stores thinned edges

    // Allocate Direction Matrix (needs double precision for angles)
    double **direction = (double **)malloc(rows * sizeof(double *));
    if (direction) {
        for(int i=0; i<rows; i++) direction[i] = (double *)malloc(cols * sizeof(double));
    }

    if (!magnitude || !direction || !nmsImage) {
        printf("Memory allocation failed!\n");
        return;
    }

    // --- STEP 2: GRADIENT AND DIRECTION CALCULATION ---
    // Using Sobel masks to find intensity change (Gx, Gy)
    int Gx[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
    int Gy[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};

    for (int i = 1; i < rows - 1; i++) {
        for (int j = 1; j < cols - 1; j++) {
            int sumX = 0, sumY = 0;

            for (int di = -1; di <= 1; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    int val = currentImage.pixels[i + di][j + dj];
                    sumX += val * Gx[di + 1][dj + 1];
                    sumY += val * Gy[di + 1][dj + 1];
                }
            }

            // Calculate Magnitude: Strength of edge
            magnitude[i][j] = (int)sqrt(sumX * sumX + sumY * sumY);

            // Calculate Direction: Angle of edge using atan2(y, x)
            // Converted to degrees for easier classification in next step
            direction[i][j] = atan2(sumY, sumX) * 180.0 / M_PI;
        }
    }
    printf("[2/4] Gradient and Direction calculated.\n");

    // --- STEP 3: NON-MAXIMUM SUPPRESSION ---
    // Thins the wide edges found by Sobel into 1-pixel wide lines.
    nonMaxSuppression(magnitude, direction, nmsImage);
    printf("[3/4] Non-Maximum Suppression applied.\n");

    // --- STEP 4: HYSTERESIS THRESHOLDING ---
    // Connects "weak" edges only if they touch "strong" edges.
    // Writes final result into `currentImage.pixels`.
    hysteresisThresholding(nmsImage, 40, 100);
    printf("[4/4] Hysteresis Thresholding applied.\n");

    // --- Clean up temporary matrices ---
    freeMatrix(magnitude, rows);
    freeMatrix(nmsImage, rows);
    for(int i=0; i<rows; i++) free(direction[i]);
    free(direction);

    printf("Canny Edge Filter applied successfully.\n");
}

// ==========================================
// FEATURE EXTRACTION (LBP)
// ==========================================

// Local Binary Patterns: Texture descriptor
// Compares center pixel to neighbors. if neighbor > center, bit is 1, else 0.
void computeLBP() {
    if (!currentImage.isLoaded) {
        printf("Error: No image loaded. Please load an image first.\n");
        return;
    }

    int **newPixels = allocateMatrix(currentImage.height, currentImage.width);
    if (newPixels == NULL) return;

    for (int i = 1; i < currentImage.height - 1; i++) {
        for (int j = 1; j < currentImage.width - 1; j++) {
            int center = currentImage.pixels[i][j];
            int lbpCode = 0;

            // Define 8 neighbors clockwise starting from Top-Left
            int neighbors[8] = {
                currentImage.pixels[i-1][j-1], // Top-left
                currentImage.pixels[i-1][j],   // Top
                currentImage.pixels[i-1][j+1], // Top-right
                currentImage.pixels[i][j+1],   // Right
                currentImage.pixels[i+1][j+1], // Bottom-right
                currentImage.pixels[i+1][j],   // Bottom
                currentImage.pixels[i+1][j-1], // Bottom-left
                currentImage.pixels[i][j-1]    // Left
            };

            // Calculate 8-bit code based on thresholding
            for (int k = 0; k < 8; k++) {
                if (neighbors[k] >= center) {
                    // Set the k-th bit to 1
                    lbpCode |= (1 << k);
                }
            }

            newPixels[i][j] = lbpCode;
        }
    }

    // Set Borders to 0
    for (int i = 0; i < currentImage.height; i++) {
        newPixels[i][0] = 0;
        newPixels[i][currentImage.width - 1] = 0;
    }
    for (int j = 0; j < currentImage.width; j++) {
        newPixels[0][j] = 0;
        newPixels[currentImage.height - 1][j] = 0;
    }

    freeMatrix(currentImage.pixels, currentImage.height);
    currentImage.pixels = newPixels;
    currentImage.maxGray = 255; // LBP produces values 0-255

    printf("LBP computed successfully!\n");
}

// ==========================================
// CANNY HELPER IMPLEMENTATIONS
// ==========================================

// Helper 1: Gaussian Filter (5x5)
// Uses a specific integer approximation of a Gaussian kernel
void applyGaussianFilter() {
    int **newPixels = allocateMatrix(currentImage.height, currentImage.width);
    if (newPixels == NULL) return;

    // 5x5 Kernel
    int kernel[5][5] = {
        {2, 4, 5, 4, 2},
        {4, 9, 12, 9, 4},
        {5, 12, 15, 12, 5},
        {4, 9, 12, 9, 4},
        {2, 4, 5, 4, 2}
    };
    int kernelSum = 159; // Sum of all kernel elements for normalization

    // Convolve
    for (int i = 2; i < currentImage.height - 2; i++) {
        for (int j = 2; j < currentImage.width - 2; j++) {
            int sum = 0;
            for (int ki = -2; ki <= 2; ki++) {
                for (int kj = -2; kj <= 2; kj++) {
                    sum += currentImage.pixels[i + ki][j + kj] * kernel[ki + 2][kj + 2];
                }
            }
            newPixels[i][j] = sum / kernelSum;
        }
    }

    // Copy original pixels for borders that weren't processed
    for(int i=0; i<currentImage.height; i++) {
        for(int j=0; j<currentImage.width; j++) {
             if(i < 2 || i >= currentImage.height-2 || j < 2 || j >= currentImage.width-2)
                newPixels[i][j] = currentImage.pixels[i][j];
        }
    }

    freeMatrix(currentImage.pixels, currentImage.height);
    currentImage.pixels = newPixels;
}

// Helper 2: Non-Maximum Suppression
// Keeps pixel only if it is the maximum (strongest) in the direction of the gradient.
void nonMaxSuppression(int **magnitude, double **direction, int **output) {
    int rows = currentImage.height;
    int cols = currentImage.width;

    // Initialize output to 0
    for(int i=0; i<rows; i++) for(int j=0; j<cols; j++) output[i][j] = 0;

    for (int i = 1; i < rows - 1; i++) {
        for (int j = 1; j < cols - 1; j++) {
            double angle = direction[i][j];
            if (angle < 0) angle += 180; // Normalize angle to 0-180 range

            int q = 255;
            int r = 255;

            // Check neighbors based on gradient direction (discretized into 4 sectors)
            
            // Sector 0: Horizontal (0 degrees) - Gradient is East-West
            // We check neighbors to the Left and Right
            if ((angle >= 0 && angle < 22.5) || (angle >= 157.5 && angle <= 180)) {
                q = magnitude[i][j+1];
                r = magnitude[i][j-1];
            }
            // Sector 1: Diagonal (45 degrees) - Gradient is NE-SW
            // We check Top-Right and Bottom-Left
            else if (angle >= 22.5 && angle < 67.5) {
                q = magnitude[i-1][j+1];
                r = magnitude[i+1][j-1];
            }
            // Sector 2: Vertical (90 degrees) - Gradient is North-South
            // We check Top and Bottom
            else if (angle >= 67.5 && angle < 112.5) {
                q = magnitude[i-1][j];
                r = magnitude[i+1][j];
            }
            // Sector 3: Anti-Diagonal (135 degrees) - Gradient is NW-SE
            // We check Top-Left and Bottom-Right
            else if (angle >= 112.5 && angle < 157.5) {
                q = magnitude[i-1][j-1];
                r = magnitude[i+1][j+1];
            }

            // Suppression Logic:
            // If the current pixel is greater than its neighbors in the gradient direction, keep it.
            // Otherwise, it's not a peak, so set it to 0.
            if (magnitude[i][j] >= q && magnitude[i][j] >= r)
                output[i][j] = magnitude[i][j];
            else
                output[i][j] = 0;
        }
    }
}

// Helper 3: Hysteresis Thresholding
// Uses two thresholds (Low and High) to identify Strong, Weak, and Non-edges.
void hysteresisThresholding(int **nmsPixels, int lowThresh, int highThresh) {
    int rows = currentImage.height;
    int cols = currentImage.width;

    int **result = allocateMatrix(rows, cols);
    if (!result) return;

    for(int i=0; i<rows; i++) for(int j=0; j<cols; j++) result[i][j] = 0;

    // --- Phase A: Initial Classification ---
    for (int i = 1; i < rows - 1; i++) {
        for (int j = 1; j < cols - 1; j++) {
            if (nmsPixels[i][j] >= highThresh) {
                result[i][j] = 255; // STRONG Edge (Definitely keep)
            } else if (nmsPixels[i][j] >= lowThresh) {
                result[i][j] = 100; // WEAK Edge (Maybe keep)
            }
            // Else remains 0 (Suppressed)
        }
    }

    // --- Phase B: Connectivity Analysis (Blob Analysis) ---
    // If a WEAK edge is connected to a STRONG edge (directly or via other weak edges),
    // it becomes STRONG. If it's isolated, it will eventually be discarded.
    int changed = 1;
    while(changed) {
        changed = 0;
        // Forward Pass (Top-Left to Bottom-Right)
        for (int i = 1; i < rows - 1; i++) {
            for (int j = 1; j < cols - 1; j++) {
                if (result[i][j] == 100) {
                    // Check all 8 neighbors. If any is 255, promote this pixel.
                    if (result[i-1][j-1]==255 || result[i-1][j]==255 || result[i-1][j+1]==255 ||
                        result[i][j-1]==255   ||                      result[i][j+1]==255 ||
                        result[i+1][j-1]==255 || result[i+1][j]==255 || result[i+1][j+1]==255) {

                        result[i][j] = 255;
                        changed = 1; // Keep looping until no more changes occur
                    }
                }
            }
        }
        // Backward Pass (Bottom-Right to Top-Left) - Helps fill gaps faster
        if(changed) {
             for (int i = rows - 2; i > 0; i--) {
                for (int j = cols - 2; j > 0; j--) {
                    if (result[i][j] == 100) {
                         if (result[i-1][j-1]==255 || result[i-1][j]==255 || result[i-1][j+1]==255 ||
                            result[i][j-1]==255   ||                      result[i][j+1]==255 ||
                            result[i+1][j-1]==255 || result[i+1][j]==255 || result[i+1][j+1]==255) {

                            result[i][j] = 255;
                        }
                    }
                }
             }
        }
    }

    // --- Phase C: Final Cleanup ---
    // Any Weak edges (100) that weren't promoted are noise. Set them to 0.
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (result[i][j] != 255) result[i][j] = 0;
        }
    }

    freeMatrix(currentImage.pixels, rows);
    currentImage.pixels = result;
}
