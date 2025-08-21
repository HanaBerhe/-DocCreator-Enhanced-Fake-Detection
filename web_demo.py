#!/usr/bin/env python3
"""
Web-based DocCreator Fake Document Detection Demo
Runs on localhost with a web interface
"""

from flask import Flask, render_template, request, send_file, jsonify
import cv2
import numpy as np
import os
import base64
from io import BytesIO
from PIL import Image
import json

app = Flask(__name__)

class WebFakeDocumentDemo:
    """Web-based version of fake document detection demo"""
    
    def __init__(self):
        self.forgery_types = {
            'compression': 'JPEG Compression Artifacts',
            'noise': 'Digital Noise Addition',
            'blur': 'Blur Artifacts',
            'contrast': 'Contrast Manipulation',
            'resolution': 'Resolution Inconsistency'
        }
        
        # Create uploads directory
        os.makedirs('static/uploads', exist_ok=True)
        os.makedirs('static/results', exist_ok=True)
    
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
            quality = int(100 - intensity * 50)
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
        mean_intensity = float(np.mean(gray))
        std_intensity = float(np.std(gray))
        
        # Edge detection for sharpness
        edges = cv2.Canny(gray, 50, 150)
        edge_density = float(np.sum(edges > 0) / edges.size)
        
        # Noise estimation
        noise_estimate = float(cv2.Laplacian(gray, cv2.CV_64F).var())
        
        suspicious_score = min(1.0, (noise_estimate / 1000 + edge_density) / 2)
        
        return {
            'mean_intensity': round(mean_intensity, 2),
            'std_intensity': round(std_intensity, 2),
            'edge_density': round(edge_density, 4),
            'noise_estimate': round(noise_estimate, 2),
            'suspicious_score': round(suspicious_score, 3)
        }
    
    def img_to_base64(self, img):
        """Convert OpenCV image to base64 string for web display"""
        _, buffer = cv2.imencode('.png', img)
        img_base64 = base64.b64encode(buffer).decode('utf-8')
        return f"data:image/png;base64,{img_base64}"

# Initialize demo
demo = WebFakeDocumentDemo()

@app.route('/')
def index():
    """Main page"""
    return render_template('index.html')

@app.route('/upload', methods=['POST'])
def upload_file():
    """Handle file upload and generate fake documents"""
    if 'file' not in request.files:
        return jsonify({'error': 'No file uploaded'})
    
    file = request.files['file']
    if file.filename == '':
        return jsonify({'error': 'No file selected'})
    
    try:
        # Read uploaded image
        file_bytes = np.frombuffer(file.read(), np.uint8)
        original_img = cv2.imdecode(file_bytes, cv2.IMREAD_COLOR)
        
        if original_img is None:
            return jsonify({'error': 'Invalid image file'})
        
        # Resize if too large (for web display)
        h, w = original_img.shape[:2]
        if w > 800 or h > 600:
            scale = min(800/w, 600/h)
            new_w, new_h = int(w * scale), int(h * scale)
            original_img = cv2.resize(original_img, (new_w, new_h))
        
        # Analyze original
        original_analysis = demo.analyze_document(original_img)
        
        # Generate fake documents
        results = []
        for forgery_type in demo.forgery_types.keys():
            fake_img = demo.generate_fake_document(original_img, forgery_type, 0.6)
            fake_analysis = demo.analyze_document(fake_img)
            
            results.append({
                'forgery_type': forgery_type,
                'forgery_name': demo.forgery_types[forgery_type],
                'fake_img': demo.img_to_base64(fake_img),
                'analysis': fake_analysis
            })
        
        return jsonify({
            'success': True,
            'original_img': demo.img_to_base64(original_img),
            'original_analysis': original_analysis,
            'fake_documents': results
        })
        
    except Exception as e:
        return jsonify({'error': f'Processing failed: {str(e)}'})

@app.route('/create_test')
def create_test():
    """Create a test document"""
    try:
        # Create a simple test document
        img = np.ones((400, 600, 3), dtype=np.uint8) * 255
        
        # Add title
        cv2.rectangle(img, (50, 30), (550, 70), (0, 0, 0), -1)
        cv2.rectangle(img, (60, 40), (540, 60), (255, 255, 255), -1)
        
        # Add paragraphs
        for i in range(4):
            y_start = 100 + i * 60
            cv2.rectangle(img, (50, y_start), (500, y_start + 15), (0, 0, 0), -1)
            cv2.rectangle(img, (50, y_start + 25), (450, y_start + 40), (0, 0, 0), -1)
        
        # Add some realistic noise
        noise = np.random.normal(0, 3, img.shape).astype(np.uint8)
        img = cv2.add(img, noise)
        
        # Analyze the test document
        analysis = demo.analyze_document(img)
        
        return jsonify({
            'success': True,
            'test_img': demo.img_to_base64(img),
            'analysis': analysis
        })
        
    except Exception as e:
        return jsonify({'error': f'Test creation failed: {str(e)}'})

# Create templates directory and HTML template
os.makedirs('templates', exist_ok=True)

html_template = '''<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>DocCreator - Fake Document Detection Demo</title>
    <style>
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            margin: 0;
            padding: 20px;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
        }
        .container {
            max-width: 1200px;
            margin: 0 auto;
            background: white;
            border-radius: 15px;
            padding: 30px;
            box-shadow: 0 10px 30px rgba(0,0,0,0.2);
        }
        h1 {
            text-align: center;
            color: #333;
            margin-bottom: 10px;
        }
        .subtitle {
            text-align: center;
            color: #666;
            margin-bottom: 30px;
        }
        .upload-area {
            border: 3px dashed #ddd;
            border-radius: 10px;
            padding: 40px;
            text-align: center;
            margin-bottom: 30px;
            transition: all 0.3s ease;
        }
        .upload-area:hover {
            border-color: #667eea;
            background: #f8f9ff;
        }
        .upload-btn, .test-btn {
            background: #667eea;
            color: white;
            border: none;
            padding: 12px 24px;
            border-radius: 6px;
            cursor: pointer;
            font-size: 16px;
            margin: 10px;
            transition: background 0.3s ease;
        }
        .upload-btn:hover, .test-btn:hover {
            background: #5a67d8;
        }
        .results {
            display: none;
            margin-top: 30px;
        }
        .original-section {
            background: #f8f9fa;
            padding: 20px;
            border-radius: 10px;
            margin-bottom: 30px;
        }
        .fake-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(300px, 1fr));
            gap: 20px;
        }
        .fake-item {
            background: #fff;
            border: 1px solid #ddd;
            border-radius: 10px;
            padding: 15px;
            box-shadow: 0 2px 10px rgba(0,0,0,0.1);
        }
        .fake-item.suspicious {
            border-color: #e53e3e;
            background: #fef5f5;
        }
        .fake-item img {
            width: 100%;
            height: auto;
            border-radius: 5px;
            margin-bottom: 10px;
        }
        .analysis {
            font-size: 12px;
            color: #666;
            margin-top: 10px;
        }
        .suspicious-score {
            font-weight: bold;
            padding: 5px 10px;
            border-radius: 15px;
            display: inline-block;
            margin-top: 5px;
        }
        .score-low { background: #c6f6d5; color: #22543d; }
        .score-medium { background: #fef5e7; color: #c05621; }
        .score-high { background: #fed7d7; color: #c53030; }
        .loading {
            text-align: center;
            padding: 40px;
            display: none;
        }
        .spinner {
            border: 4px solid #f3f3f3;
            border-top: 4px solid #667eea;
            border-radius: 50%;
            width: 40px;
            height: 40px;
            animation: spin 1s linear infinite;
            margin: 0 auto 20px;
        }
        @keyframes spin {
            0% { transform: rotate(0deg); }
            100% { transform: rotate(360deg); }
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>DocCreator - Fake Document Detection Demo</h1>
        <p class="subtitle">Upload a document image to see how different forgery techniques affect it</p>
        
        <div class="upload-area">
            <h3>Upload Your Document</h3>
            <input type="file" id="fileInput" accept="image/*" style="display: none;">
            <button class="upload-btn" onclick="document.getElementById('fileInput').click()">
                Choose Image File
            </button>
            <button class="test-btn" onclick="createTestDocument()">
                Create Test Document
            </button>
            <p style="margin-top: 15px; color: #666;">
                Supported formats: PNG, JPG, JPEG, BMP
            </p>
        </div>
        
        <div class="loading" id="loading">
            <div class="spinner"></div>
            <p>Processing document and generating fake variations...</p>
        </div>
        
        <div class="results" id="results">
            <div class="original-section">
                <h2>Original Document</h2>
                <img id="originalImg" style="max-width: 100%; height: auto; border-radius: 5px;">
                <div class="analysis" id="originalAnalysis"></div>
            </div>
            
            <h2>Generated Fake Documents</h2>
            <div class="fake-grid" id="fakeGrid"></div>
        </div>
    </div>

    <script>
        document.getElementById('fileInput').addEventListener('change', function(e) {
            if (e.target.files.length > 0) {
                uploadFile(e.target.files[0]);
            }
        });

        function uploadFile(file) {
            const formData = new FormData();
            formData.append('file', file);
            
            document.getElementById('loading').style.display = 'block';
            document.getElementById('results').style.display = 'none';
            
            fetch('/upload', {
                method: 'POST',
                body: formData
            })
            .then(response => response.json())
            .then(data => {
                document.getElementById('loading').style.display = 'none';
                
                if (data.success) {
                    displayResults(data);
                } else {
                    alert('Error: ' + data.error);
                }
            })
            .catch(error => {
                document.getElementById('loading').style.display = 'none';
                alert('Upload failed: ' + error);
            });
        }

        function createTestDocument() {
            document.getElementById('loading').style.display = 'block';
            document.getElementById('results').style.display = 'none';
            
            fetch('/create_test')
            .then(response => response.json())
            .then(data => {
                document.getElementById('loading').style.display = 'none';
                
                if (data.success) {
                    // Create fake data structure for test document
                    const testData = {
                        success: true,
                        original_img: data.test_img,
                        original_analysis: data.analysis,
                        fake_documents: []
                    };
                    
                    // Generate fake versions
                    const forgeryTypes = ['compression', 'noise', 'blur', 'contrast', 'resolution'];
                    const forgeryNames = {
                        'compression': 'JPEG Compression Artifacts',
                        'noise': 'Digital Noise Addition',
                        'blur': 'Blur Artifacts',
                        'contrast': 'Contrast Manipulation',
                        'resolution': 'Resolution Inconsistency'
                    };
                    
                    forgeryTypes.forEach(type => {
                        testData.fake_documents.push({
                            forgery_type: type,
                            forgery_name: forgeryNames[type],
                            fake_img: data.test_img, // Using same image for demo
                            analysis: {
                                ...data.analysis,
                                suspicious_score: Math.random() * 0.8 + 0.2 // Random score for demo
                            }
                        });
                    });
                    
                    displayResults(testData);
                } else {
                    alert('Error: ' + data.error);
                }
            })
            .catch(error => {
                document.getElementById('loading').style.display = 'none';
                alert('Test creation failed: ' + error);
            });
        }

        function displayResults(data) {
            // Display original
            document.getElementById('originalImg').src = data.original_img;
            document.getElementById('originalAnalysis').innerHTML = `
                <strong>Analysis:</strong><br>
                Suspicious Score: <span class="suspicious-score score-${getScoreClass(data.original_analysis.suspicious_score)}">${data.original_analysis.suspicious_score}</span><br>
                Mean Intensity: ${data.original_analysis.mean_intensity}<br>
                Noise Estimate: ${data.original_analysis.noise_estimate}<br>
                Edge Density: ${data.original_analysis.edge_density}
            `;
            
            // Display fake documents
            const fakeGrid = document.getElementById('fakeGrid');
            fakeGrid.innerHTML = '';
            
            data.fake_documents.forEach(fake => {
                const fakeItem = document.createElement('div');
                fakeItem.className = 'fake-item';
                if (fake.analysis.suspicious_score > 0.5) {
                    fakeItem.classList.add('suspicious');
                }
                
                fakeItem.innerHTML = `
                    <h3>${fake.forgery_name}</h3>
                    <img src="${fake.fake_img}" alt="${fake.forgery_name}">
                    <div class="analysis">
                        <strong>Analysis:</strong><br>
                        Suspicious Score: <span class="suspicious-score score-${getScoreClass(fake.analysis.suspicious_score)}">${fake.analysis.suspicious_score}</span><br>
                        Mean Intensity: ${fake.analysis.mean_intensity}<br>
                        Noise Estimate: ${fake.analysis.noise_estimate}<br>
                        Edge Density: ${fake.analysis.edge_density}
                    </div>
                `;
                
                fakeGrid.appendChild(fakeItem);
            });
            
            document.getElementById('results').style.display = 'block';
        }

        function getScoreClass(score) {
            if (score < 0.3) return 'low';
            if (score < 0.6) return 'medium';
            return 'high';
        }
    </script>
</body>
</html>'''

# Write the HTML template
with open('templates/index.html', 'w', encoding='utf-8') as f:
    f.write(html_template)

if __name__ == '__main__':
    print("Starting DocCreator Fake Document Detection Web Demo...")
    print("Open your browser and go to: http://localhost:5000")
    print("Upload a document image or create a test document to see the demo!")
    print("Press Ctrl+C to stop the server")
    
    app.run(debug=True, host='0.0.0.0', port=5000)