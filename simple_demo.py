#!/usr/bin/env python3
"""
Lightweight DocCreator Fake Document Detection Demo
This demonstrates the concepts without requiring the full C++ build
"""

import cv2
import numpy as np
import os
import argparse
from pathlib import Path

class SimpleFakeDocumentDemo:
    """Simplified version of fake document detection concepts"""
    
    def __init__(self):
        self.forgery_types = {
            'compression': 'JPEG Compression Artifacts',
            'noise': 'Digital Noise Addition',
            'blur': 'Blur Artifacts',
            'contrast': 'Contrast Manipulation',
            'resolution': 'Resolution Inconsistency'
        }
    
    def apply_compression_artifacts(self, img, quality=50):
        """Simulate JPEG compression artifacts"""
        encode_param = [int(cv2.IMWRITE_JPEG_QUALITY), quality]
        _, encimg = cv2.imencode('.jpg', img, encode_param)
        return cv2.imdecode(encimg, 1)
    
    def apply_digital_noise(self, img, intensity=0.1):
        """Add digital noise"""
        noise = np.random.normal(0, intensity * 255, img.shape).astype(np.uint8)
        return cv2.add(img, noise)
    
    def apply_blur_artifacts(self, img, kernel_size=3):
        """Apply blur artifacts"""
        return cv2.GaussianBlur(img, (kernel_size, kernel_size), 0)
    
    def apply_contrast_manipulation(self, img, alpha=1.2, beta=10):
        """Manipulate contrast and brightness"""
        return cv2.convertScaleAbs(img, alpha=alpha, beta=beta)
    
    def apply_resolution_inconsistency(self, img, scale_factor=0.7):
        """Simulate resolution inconsistency"""
        h, w = img.shape[:2]
        small = cv2.resize(img, (int(w * scale_factor), int(h * scale_factor)))
        return cv2.resize(small, (w, h))
    
    def generate_fake_document(self, original_img, forgery_type='compression', intensity=0.5):
        """Generate a fake document with specified forgery type"""
        if forgery_type == 'compression':
            quality = int(100 - intensity * 50)  # Lower quality = more artifacts
            return self.apply_compression_artifacts(original_img, quality)
        elif forgery_type == 'noise':
            return self.apply_digital_noise(original_img, intensity * 0.2)
        elif forgery_type == 'blur':
            kernel_size = int(1 + intensity * 6)
            if kernel_size % 2 == 0:
                kernel_size += 1
            return self.apply_blur_artifacts(original_img, kernel_size)
        elif forgery_type == 'contrast':
            alpha = 1.0 + intensity * 0.5
            beta = intensity * 20
            return self.apply_contrast_manipulation(original_img, alpha, beta)
        elif forgery_type == 'resolution':
            scale = 1.0 - intensity * 0.4
            return self.apply_resolution_inconsistency(original_img, scale)
        else:
            return original_img
    
    def analyze_document(self, img):
        """Simple document analysis"""
        gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY) if len(img.shape) == 3 else img
        
        # Calculate basic metrics
        mean_intensity = np.mean(gray)
        std_intensity = np.std(gray)
        
        # Edge detection for sharpness
        edges = cv2.Canny(gray, 50, 150)
        edge_density = np.sum(edges > 0) / edges.size
        
        # Noise estimation
        noise_estimate = cv2.Laplacian(gray, cv2.CV_64F).var()
        
        return {
            'mean_intensity': mean_intensity,
            'std_intensity': std_intensity,
            'edge_density': edge_density,
            'noise_estimate': noise_estimate,
            'suspicious_score': min(1.0, (noise_estimate / 1000 + edge_density) / 2)
        }
    
    def create_demo_dataset(self, input_image_path, output_dir):
        """Create a demo dataset"""
        # Load original image
        original = cv2.imread(input_image_path)
        if original is None:
            print(f"Error: Could not load image from {input_image_path}")
            return False
        
        # Create output directory
        Path(output_dir).mkdir(parents=True, exist_ok=True)
        
        # Save original
        cv2.imwrite(f"{output_dir}/original.png", original)
        
        print(f"Creating fake document variations...")
        print(f"Original image size: {original.shape[1]}x{original.shape[0]}")
        
        # Generate fake variations
        results = []
        for forgery_type in self.forgery_types.keys():
            for intensity in [0.3, 0.6, 0.9]:
                fake_img = self.generate_fake_document(original, forgery_type, intensity)
                filename = f"fake_{forgery_type}_intensity_{int(intensity*100)}.png"
                filepath = f"{output_dir}/{filename}"
                cv2.imwrite(filepath, fake_img)
                
                # Analyze the fake document
                analysis = self.analyze_document(fake_img)
                results.append({
                    'filename': filename,
                    'forgery_type': forgery_type,
                    'intensity': intensity,
                    'analysis': analysis
                })
                
                print(f"Generated: {filename} (Suspicious Score: {analysis['suspicious_score']:.3f})")
        
        # Analyze original for comparison
        original_analysis = self.analyze_document(original)
        print(f"\nOriginal Document Analysis:")
        print(f"  Suspicious Score: {original_analysis['suspicious_score']:.3f}")
        print(f"  Mean Intensity: {original_analysis['mean_intensity']:.1f}")
        print(f"  Noise Estimate: {original_analysis['noise_estimate']:.1f}")
        
        # Save analysis report
        with open(f"{output_dir}/analysis_report.txt", 'w') as f:
            f.write("DocCreator Fake Document Detection Demo - Analysis Report\n")
            f.write("=" * 60 + "\n\n")
            f.write(f"Original Document Analysis:\n")
            f.write(f"  Suspicious Score: {original_analysis['suspicious_score']:.3f}\n")
            f.write(f"  Mean Intensity: {original_analysis['mean_intensity']:.1f}\n")
            f.write(f"  Noise Estimate: {original_analysis['noise_estimate']:.1f}\n\n")
            
            f.write("Fake Document Analysis:\n")
            for result in results:
                f.write(f"\n{result['filename']}:\n")
                f.write(f"  Forgery Type: {self.forgery_types[result['forgery_type']]}\n")
                f.write(f"  Intensity: {result['intensity']:.1f}\n")
                f.write(f"  Suspicious Score: {result['analysis']['suspicious_score']:.3f}\n")
                f.write(f"  Noise Estimate: {result['analysis']['noise_estimate']:.1f}\n")
        
        print(f"\nDemo dataset created successfully!")
        print(f"Location: {output_dir}")
        print(f"Files generated: {len(results) + 1} images + analysis report")
        
        return True

def main():
    parser = argparse.ArgumentParser(description='DocCreator Fake Document Detection Demo')
    parser.add_argument('input_image', help='Path to input document image')
    parser.add_argument('--output', '-o', default='./demo_output', 
                       help='Output directory for demo results')
    
    args = parser.parse_args()
    
    if not os.path.exists(args.input_image):
        print(f"Error: Input image '{args.input_image}' not found!")
        return 1
    
    demo = SimpleFakeDocumentDemo()
    success = demo.create_demo_dataset(args.input_image, args.output)
    
    if success:
        print(f"\n🎉 Demo completed successfully!")
        print(f"📁 Check the output directory: {args.output}")
        print(f"📊 View the analysis report: {args.output}/analysis_report.txt")
        return 0
    else:
        print("❌ Demo failed!")
        return 1

if __name__ == "__main__":
    exit(main())