#!/usr/bin/env python3
"""
Explain what each metric means with visual examples
"""

import cv2
import numpy as np
import matplotlib.pyplot as plt

def create_examples():
    """Create visual examples showing what each metric detects"""
    
    # Create base document
    base_doc = np.ones((300, 400, 3), dtype=np.uint8) * 240  # Light gray background
    
    # Add text
    cv2.rectangle(base_doc, (50, 50), (350, 80), (0, 0, 0), -1)  # Title
    cv2.rectangle(base_doc, (55, 55), (345, 75), (240, 240, 240), -1)
    
    for i in range(3):
        y = 100 + i * 40
        cv2.rectangle(base_doc, (50, y), (300, y + 15), (0, 0, 0), -1)  # Text lines
    
    examples = {}
    
    # 1. AUTHENTIC DOCUMENT
    authentic = base_doc.copy()
    # Add minimal realistic noise
    noise = np.random.normal(0, 2, authentic.shape).astype(np.uint8)
    authentic = cv2.add(authentic, noise)
    examples['authentic'] = authentic
    
    # 2. HIGH NOISE (Digital manipulation)
    high_noise = base_doc.copy()
    noise = np.random.normal(0, 25, high_noise.shape).astype(np.uint8)
    high_noise = cv2.add(high_noise, noise)
    examples['high_noise'] = high_noise
    
    # 3. COMPRESSION ARTIFACTS
    compressed = base_doc.copy()
    _, encoded = cv2.imencode('.jpg', compressed, [cv2.IMWRITE_JPEG_QUALITY, 10])
    compressed = cv2.imdecode(encoded, cv2.IMREAD_COLOR)
    examples['compressed'] = compressed
    
    # 4. INCONSISTENT EDGES (Mixed resolution)
    mixed_edges = base_doc.copy()
    # Blur part of the document
    roi = mixed_edges[100:200, 100:300]
    blurred_roi = cv2.GaussianBlur(roi, (7, 7), 0)
    mixed_edges[100:200, 100:300] = blurred_roi
    examples['mixed_edges'] = mixed_edges
    
    # 5. BRIGHTNESS INCONSISTENCY
    brightness_issue = base_doc.copy()
    # Make part of the document darker
    brightness_issue[150:250, 200:350] = brightness_issue[150:250, 200:350] * 0.6
    examples['brightness_issue'] = brightness_issue
    
    return examples

def analyze_example(img, name):
    """Analyze an example image and explain the results"""
    gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
    
    # Calculate metrics
    mean_intensity = np.mean(gray)
    noise_estimate = cv2.Laplacian(gray, cv2.CV_64F).var()
    
    edges = cv2.Canny(gray, 50, 150)
    edge_density = np.sum(edges > 0) / edges.size
    
    suspicious_score = min(1.0, (noise_estimate / 1000 + abs(edge_density - 0.1) * 5) / 2)
    
    print(f"\n=== {name.upper()} DOCUMENT ===")
    print(f"Mean Intensity: {mean_intensity:.1f}")
    print(f"  → Normal range: 200-240 (white background with black text)")
    if mean_intensity < 180:
        print(f"  ⚠️  SUSPICIOUS: Too dark, possible lighting manipulation")
    elif mean_intensity > 250:
        print(f"  ⚠️  SUSPICIOUS: Too bright, possible overexposure")
    else:
        print(f"  ✅ NORMAL: Good brightness level")
    
    print(f"\nNoise Estimate: {noise_estimate:.1f}")
    print(f"  → Normal range: 0-100 (clean), 100-500 (scanned)")
    if noise_estimate > 500:
        print(f"  ⚠️  SUSPICIOUS: High noise, possible digital manipulation")
    elif noise_estimate > 100:
        print(f"  ⚠️  MODERATE: Medium noise, possibly scanned or compressed")
    else:
        print(f"  ✅ NORMAL: Low noise, clean document")
    
    print(f"\nEdge Density: {edge_density:.4f}")
    print(f"  → Normal range: 0.05-0.15 (consistent text)")
    if edge_density < 0.03:
        print(f"  ⚠️  SUSPICIOUS: Too few edges, possible blur or low resolution")
    elif edge_density > 0.2:
        print(f"  ⚠️  SUSPICIOUS: Too many edges, possible noise or artifacts")
    else:
        print(f"  ✅ NORMAL: Good edge consistency")
    
    print(f"\nSuspicious Score: {suspicious_score:.3f}")
    if suspicious_score < 0.3:
        print(f"  ✅ LIKELY AUTHENTIC")
    elif suspicious_score < 0.6:
        print(f"  ⚠️  UNCERTAIN - Needs closer inspection")
    else:
        print(f"  🚨 LIKELY FAKE - High probability of manipulation")
    
    return {
        'mean_intensity': mean_intensity,
        'noise_estimate': noise_estimate,
        'edge_density': edge_density,
        'suspicious_score': suspicious_score
    }

def main():
    print("🔍 DOCUMENT ANALYSIS METRICS EXPLAINED")
    print("=" * 50)
    
    examples = create_examples()
    
    # Analyze each example
    for name, img in examples.items():
        analyze_example(img, name)
        
        # Save example image
        cv2.imwrite(f'example_{name}.png', img)
    
    print("\n" + "=" * 50)
    print("📊 SUMMARY OF WHAT EACH METRIC DETECTS:")
    print("=" * 50)
    
    print("\n1. MEAN INTENSITY:")
    print("   • Detects lighting inconsistencies")
    print("   • Identifies overexposed/underexposed regions")
    print("   • Spots documents with unnatural brightness")
    
    print("\n2. NOISE ESTIMATE:")
    print("   • Detects digital manipulation artifacts")
    print("   • Identifies compression/recompression")
    print("   • Spots copy-paste boundaries")
    print("   • Measures overall image quality")
    
    print("\n3. EDGE DENSITY:")
    print("   • Detects mixed resolution content")
    print("   • Identifies inconsistent font rendering")
    print("   • Spots blur/sharpness inconsistencies")
    print("   • Measures text quality consistency")
    
    print("\n4. SUSPICIOUS SCORE:")
    print("   • Combines all metrics into one decision")
    print("   • Provides overall authenticity assessment")
    print("   • Guides human review priorities")
    
    print("\n🎯 REAL-WORLD EXAMPLES:")
    print("• Authentic scan: Low noise, consistent edges, normal brightness")
    print("• Copy-paste fake: High noise at boundaries, mixed edge density")
    print("• Compressed fake: High noise, compression artifacts")
    print("• Photo manipulation: Brightness inconsistencies, edge problems")
    
    print(f"\n📁 Example images saved as: example_*.png")

if __name__ == "__main__":
    main()