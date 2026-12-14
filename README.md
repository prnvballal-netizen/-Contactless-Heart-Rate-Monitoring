# Non-Contact Real-Time Heart Rate Monitoring Using ESP32-CAM and rPPG
A low-cost, camera-based heart rate monitoring prototype that explores contactless heart rate estimation using Remote Photoplethysmography (rPPG), image processing and digital signal processing.

## Project Overview
Traditional heart rate monitoring systems generally require physical contact through sensors or wearable devices.
Our project explores an alternative approach: estimating heart rate using a camera without requiring physical contact.
We developed a prototype using the **ESP32-CAM (AI-Thinker)** to capture facial images and extract subtle changes in skin colour associated with blood volume variations.
The extracted signals are processed using rPPG techniques to estimate heart rate in Beats Per Minute (BPM).
Our primary objective was to explore an affordable, low-budget monitoring system using readily available hardware.

## Objectives
- Develop a low-cost contactless heart rate monitoring prototype.
- Extract facial skin colour variations using ESP32-CAM.
- Implement rPPG-based signal processing.
- Compare CHROM and Green Channel approaches.
- Estimate heart rate using Fast Fourier Transform (FFT).
- Display heart rate and signal quality through a dashboard.

## How Does It Work?
The system follows these major steps:
1. **Image Acquisition:** ESP32-CAM captures facial images.
2. **Skin Region Extraction:** A predefined facial region is processed using YCbCr-based skin segmentation.
3. **RGB Extraction:** Average Red, Green and Blue values are calculated from detected skin pixels.
4. **Signal Processing:** RGB variations are processed using the CHROM algorithm and Green Channel method.
5. **Frequency Analysis:** FFT identifies the dominant frequency in the pulse-related signal.
6. **Heart Rate Estimation:** The dominant frequency is converted into BPM.
7. **Visualization:** The dashboard displays estimated heart rate and Signal Quality Index (SQI).

## Technologies Used
 Category -> Technology:
 Microcontroller -> ESP32-CAM (AI-Thinker) 
 Camera -> OV2640 
 Programming -> Embedded C++ 
 Development Environment -> Arduino IDE 
 Signal Processing -> CHROM Algorithm 
 Frequency Analysis -> Fast Fourier Transform (FFT) 
 Image Processing -> RGB Extraction, YCbCr Skin Segmentation 
 Dashboard -> HTML, CSS, JavaScript 
 Visualization -> Chart.js 
 Communication -> Serial Communication, Web Serial API 

## Algorithms Implemented
**1. CHROM Algorithm**
Uses chrominance-based signal extraction to identify pulse-related variations while reducing the influence of skin-tone changes.
**2. Green Channel Method**
Uses variations in the green colour channel to extract a pulse-related signal.
**3. Fast Fourier Transform (FFT)**
Converts the extracted signal into the frequency domain to identify the dominant frequency associated with heart rate.
**4. Signal Quality Index (SQI)**
Estimates signal quality using spectral peak purity and correlation-based measurements.

## Project Structure
```
Contactless-Heart-Rate-Monitoring/
│
├── Code/
│   ├── edi_code/
│   │   └── edi_code.ino
│   │
│   └── code_2/
│       └── code_2.ino
│
├── VitalsDashboard/
│   └── index.html
│
├── Output Photos/
│   ├── complete.png
│   ├── midsem.png
│   └── screenshots...
│
├── Documentation/
│   └── Project Handbook
│
└── README.md
```

## Challenges & Limitations
Developing this prototype involved several unexpected challenges:
- Maintaining consistent lighting conditions.
- Extracting reliable RGB signals from facial skin regions.
- Handling noise and variations in captured images.
- Working within the processing and memory limitations of ESP32-CAM.
- Balancing affordability with estimation accuracy.
Since the project prioritizes low-cost hardware, certain hardware and environmental limitations affect the consistency of the results.
This is an experimental prototype and has not been clinically validated. It is not intended for medical diagnosis or treatment.

## Future Improvements
- Improve facial region detection and tracking.
- Implement better noise and motion artifact reduction.
- Improve signal quality and heart rate estimation accuracy.
- Explore more advanced rPPG algorithms.
- Perform extensive testing under different lighting and environmental conditions.
- Improve real-time monitoring and dashboard functionality.

## Team Members
Information Technology, VIT Pune**
- Pranav Ballal
- Parth Bhagwat
- Sushrut Bhat
- Avishkar Bhosale
  
##  Project Domain
Engineering Design and Innovation (EDI)  
Vishwakarma Institute of Technology, Pune  
Academic Year: 2026–2027

This project represents our attempt to turn an innovative idea into an affordable working prototype while learning through experimentation, challenges and continuous improvement.
