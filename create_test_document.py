#!/usr/bin/env python3
"""
Create a test document image for the fake document detection demo
"""

import cv2
import numpy as np

def create_test_document():
    """Create a simple test document image"""
    # Create a white background
    img = np.ones((800, 600, 3), dtype=np.uint8) * 255
    
    # Add some text-like rectangles to simulate a document
    # Title
    cv2.rectangle(img, (50, 50), (550, 100), (0, 0, 0), -1)
    cv2.rectangle(img, (60, 60), (540, 90), (255, 255, 255), -1)
    
    # Paragraphs
    for i in range(5):
        y_start = 150 + i * 80
        # Main text blocks
        cv2.rectangle(img, (50, y_start), (500, y_start + 20), (0, 0, 0), -1)
        cv2.rectangle(img, (50, y_start + 30), (450, y_start + 50), (0, 0, 0), -1)
        cv2.rectangle(img, (50, y_start + 60), (480, y_start + 70), (0, 0, 0), -1)
    
    # Add some noise to make it more realistic
    noise = np.random.normal(0, 5, img.shape).astype(np.uint8)
    img = cv2.add(img, noise)
    
    # Save the test document
    cv2.imwrite('test_document.png', img)
    print("✅ Test document created: test_document.png")
    print("📄 Image size: 600x800 pixels")
    print("🎯 Ready for fake document detection demo!")

if __name__ == "__main__":
    create_test_document()