#!/usr/bin/env python3
"""
Enhanced Web Demo with Real Fake Document Detection
"""

from flask import Flask, render_template_string, request, jsonify
import cv2
import numpy as np
import os
import base64

app = Flask(__name__)

# Enhanced HTML template with better detection display
HTML_TEMPLATE = """
<!DOCTYPE html>
<html>
<head>
    <title>DocCreator - Advanced Fake Detection Demo</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 40px; background: #f5f5f5; }
        .container { max-width: 1200px; margin: 0 auto; background: white; padding: 30px; border-radius: 10px; }
        h1 { color: #333; text-align: center; }
        .upload-area { border: 2px dashed #ccc; padding: 40px; text-align: center; margin: 20px 0; }
        button { background: #007bff; color: white; border: none; padding: 10px 20px; border-radius: 5px; cursor: pointer; margin: 5px; }
        button:hover { background: #0056b3; }
        .results { margin-top: 30px; }
        .detection-result { 
            padding: 20px; 
            border-radius: 10px; 
            margin: 20px 0; 
            text-align: center;
            font-size: 18px;
            font-weight: bold;
        }
        .authentic { background: #d4edda; color: #155724; border: 2px solid #c3e6cb; }
        .suspicious { background: #f8d7da; color: #721c24; border: 2px solid #f5c6cb; }
        .uncertain { background: #fff3cd; color: #856404; border: 2px solid #ffeaa7; }
        .analysis-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 30px; margin: 20px 0; }
        .analysis-section { border: 1px solid #ddd; padding: 20px; border-radius: 10px; }
        .fake-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(250px, 1fr)); gap: 20px; margin-top: 20px; }
        .fake-item { border: 1px solid #ddd; padding: 15px; border-radius: 5px; background: #fafafa; }
        .fake-item img { width: 100%; height: auto; }
        .score { padding: 5px 10px; border-radius: 15px; font-weight: bold; }
        .score-low { background: #d4edda; color: #155724; }
        .score-medium { background: #fff3cd; color: #856404; }
        .score-high { background: #f8d7da; color: #721c24; }
        .metric { margin: 10px 0; padding: 10px; background: #f8f9fa; border-radius: 5px; }
        .warning { background: #fff3cd; color: #856404; padding: 15px; border-radius: 5px; margin: 10px 0; }
    </style>
</head>
<body>
    <div class="container">
        <h1>DocCreator - Advanced Fake Document Detection</h1>
        <p style="text-align: center; color: #666;">Upload any document to detect if it's authentic or fake, then see how different forgery techniques work</p>
        
        <div class="upload-area">
            <h3>Upload Document or Create Test</h3>
            <input type="file" id="fileInput" accept="image/*" style="display: none;">
            <button onclick="document.getElementById('fileInput').click()">Upload Image</button>
            <button onclick="createTest()">Create Test Document</button>
            <button onclick="createFakeTest()">Create Pre-Fake Document</button>
        </div>
        
        <div id="loading" style="display: none; text-align: center;">
            <p>Analyzing document for authenticity...</p>
        </div>
        
        <div id="results" style="display: none;">
            <div id="detection-result"></div>
            <div id="content"></div>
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
                    showResults(data);
                } else {
                    alert('Error: ' + data.error);
                }
            });
        }

        function createTest() {
            document.getElementById('loading').style.display = 'block';
            fetch('/test')
            .then(response => response.json())
            .then(data => {
                document.getElementById('loading').style.display = 'none';
                if (data.success) {
                    showResults(data);
                }
            });
        }

        function createFakeTest() {
            document.getElementById('loading').style.display = 'block';
            fetch('/fake_test')
            .then(response => response.json())
            .then(data => {
                document.getElementById('loading').style.display = 'none';
                if (data.success) {
                    showResults(data);
                }
            });
        }

        function showResults(data) {
            // Show detection result
            let detectionClass = 'uncertain';
            let detectionText = 'UNCERTAIN - Unable to determine authenticity';
            
            if (data.authenticity_score < 0.3) {
                detectionClass = 'authentic';
                detectionText = 'LIKELY AUTHENTIC - Low suspicious activity detected';
            } else if (data.authenticity_score > 0.6) {
                detectionClass = 'suspicious';
                detectionText = 'LIKELY FAKE - High suspicious activity detected';
            } else {
                detectionClass = 'uncertain';
                detectionText = 'UNCERTAIN - Moderate suspicious activity detected';
            }
            
            document.getElementById('detection-result').innerHTML = 
                '<div class="detection-result ' + detectionClass + '">' + detectionText + '</div>';
            
            // Show analysis
            let html = '<div class="analysis-grid">';
            
            // Original analysis
            html += '<div class="analysis-section">';
            html += '<h3>Document Analysis</h3>';
            html += '<img src="' + data.original + '" style="max-width: 100%; max-height: 300px;"><br>';
            html += '<div class="metric"><strong>Authenticity Score:</strong> <span class="score score-' + getScoreClass(data.authenticity_score) + '">' + data.authenticity_score + '</span></div>';
            html += '<div class="metric"><strong>Compression Artifacts:</strong> ' + data.analysis.compression_score + '</div>';
            html += '<div class="metric"><strong>Noise Level:</strong> ' + data.analysis.noise_level + '</div>';
            html += '<div class="metric"><strong>Edge Consistency:</strong> ' + data.analysis.edge_consistency + '</div>';
            html += '<div class="metric"><strong>Color Consistency:</strong> ' + data.analysis.color_consistency + '</div>';
            
            if (data.authenticity_score > 0.4) {
                html += '<div class="warning"><strong>Suspicious Indicators Found:</strong><br>';
                if (data.analysis.compression_score > 0.5) html += '• High compression artifacts<br>';
                if (data.analysis.noise_level > 0.5) html += '• Unusual noise patterns<br>';
                if (data.analysis.edge_consistency < 0.5) html += '• Inconsistent edges<br>';
                if (data.analysis.color_consistency < 0.5) html += '• Color inconsistencies<br>';
                html += '</div>';
            }
            
            html += '</div>';
            
            // Comparison section
            html += '<div class="analysis-section">';
            html += '<h3>How Forgeries Would Look</h3>';
            html += '<p>Even if your document is authentic, here\'s how different forgery techniques would affect it:</p>';
            html += '<div class="fake-grid">';
            data.fakes.forEach(fake => {
                html += '<div class="fake-item">';
                html += '<h4>' + fake.name + '</h4>';
                html += '<img src="' + fake.image + '">';
                html += '<p>Suspicious Score: <span class="score score-' + getScoreClass(fake.score) + '">' + fake.score + '</span></p>';
                html += '</div>';
            });
            html += '</div></div>';
            
            html += '</div>';
            
            document.getElementById('content').innerHTML = html;
            document.getElementById('results').style.display = 'block';
        }

        function getScoreClass(score) {
            if (score < 0.3) return 'low';
            if (score < 0.6) return 'medium';
            return 'high';
        }
    </script>
</body>
</html>
"""

def img_to_base64(img):
    """Convert image to base64"""
    _, buffer = cv2.imencode('.png', img)
    return "data:image/png;base64," + base64.b64encode(buffer).decode()

def create_test_image():
    """Create a clean authentic test document"""
    img = np.ones((400, 500, 3), dtype=np.uint8) * 255
    
    # Add title
    cv2.rectangle(img, (30, 30), (470, 70), (0, 0, 0), -1)
    cv2.rectangle(img, (35, 35), (465, 65), (255, 255, 255), -1)
    
    # Add text blocks
    for i in range(5):
        y = 90 + i * 50
        cv2.rectangle(img, (30, y), (450, y + 15), (0, 0, 0), -1)
        cv2.rectangle(img, (30, y + 20), (400, y + 35), (0, 0, 0), -1)
    
    # Add minimal realistic noise
    noise = np.random.normal(0, 2, img.shape).astype(np.uint8)
    img = cv2.add(img, noise)
    
    return img

def create_fake_test_image():
    """Create a document that's already been tampered with"""
    img = create_test_image()
    
    # Apply multiple forgery techniques to make it obviously fake
    # Heavy compression
    _, encoded = cv2.imencode('.jpg', img, [cv2.IMWRITE_JPEG_QUALITY, 20])
    img = cv2.imdecode(encoded, cv2.IMREAD_COLOR)
    
    # Add noise
    noise = np.random.normal(0, 15, img.shape).astype(np.uint8)
    img = cv2.add(img, noise)
    
    # Apply blur to some regions
    h, w = img.shape[:2]
    roi = img[100:200, 100:300]
    blurred_roi = cv2.GaussianBlur(roi, (7, 7), 0)
    img[100:200, 100:300] = blurred_roi
    
    return img

def apply_fake_effect(img, effect_type):
    """Apply fake effects"""
    if effect_type == "compression":
        _, encoded = cv2.imencode('.jpg', img, [cv2.IMWRITE_JPEG_QUALITY, 30])
        return cv2.imdecode(encoded, cv2.IMREAD_COLOR)
    elif effect_type == "noise":
        noise = np.random.normal(0, 20, img.shape).astype(np.uint8)
        return cv2.add(img, noise)
    elif effect_type == "blur":
        return cv2.GaussianBlur(img, (5, 5), 0)
    elif effect_type == "contrast":
        return cv2.convertScaleAbs(img, alpha=1.3, beta=15)
    return img

def analyze_authenticity(img):
    """Advanced authenticity analysis"""
    gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
    
    # 1. Compression artifact detection
    # Look for JPEG block artifacts
    dct = cv2.dct(np.float32(gray))
    compression_score = min(1.0, np.std(dct) / 1000)
    
    # 2. Noise analysis
    # Unusual noise patterns indicate manipulation
    noise_var = cv2.Laplacian(gray, cv2.CV_64F).var()
    noise_level = min(1.0, noise_var / 2000)
    
    # 3. Edge consistency
    edges = cv2.Canny(gray, 50, 150)
    edge_density = np.sum(edges > 0) / edges.size
    edge_consistency = 1.0 - min(1.0, abs(edge_density - 0.1) * 10)
    
    # 4. Color consistency (for color images)
    if len(img.shape) == 3:
        b, g, r = cv2.split(img)
        color_std = (np.std(b) + np.std(g) + np.std(r)) / 3
        color_consistency = 1.0 - min(1.0, abs(color_std - 50) / 100)
    else:
        color_consistency = 1.0
    
    # Calculate overall authenticity score
    # Lower score = more authentic, higher score = more suspicious
    authenticity_score = (
        compression_score * 0.3 +
        noise_level * 0.3 +
        (1.0 - edge_consistency) * 0.2 +
        (1.0 - color_consistency) * 0.2
    )
    
    return {
        'authenticity_score': round(authenticity_score, 3),
        'compression_score': round(compression_score, 3),
        'noise_level': round(noise_level, 3),
        'edge_consistency': round(edge_consistency, 3),
        'color_consistency': round(color_consistency, 3)
    }

@app.route('/')
def index():
    return render_template_string(HTML_TEMPLATE)

@app.route('/test')
def test():
    """Create authentic test document"""
    try:
        original = create_test_image()
        analysis = analyze_authenticity(original)
        
        fakes = []
        effects = [("Heavy Compression", "compression"), ("Digital Noise", "noise"), 
                  ("Blur Artifacts", "blur"), ("Contrast Manipulation", "contrast")]
        
        for name, effect in effects:
            fake_img = apply_fake_effect(original, effect)
            fake_analysis = analyze_authenticity(fake_img)
            fakes.append({
                "name": name,
                "image": img_to_base64(fake_img),
                "score": fake_analysis['authenticity_score']
            })
        
        return jsonify({
            "success": True,
            "original": img_to_base64(original),
            "authenticity_score": analysis['authenticity_score'],
            "analysis": analysis,
            "fakes": fakes
        })
    except Exception as e:
        return jsonify({"success": False, "error": str(e)})

@app.route('/fake_test')
def fake_test():
    """Create pre-tampered fake document"""
    try:
        original = create_fake_test_image()  # This is already fake
        analysis = analyze_authenticity(original)
        
        fakes = []
        effects = [("More Compression", "compression"), ("More Noise", "noise"), 
                  ("More Blur", "blur"), ("More Contrast", "contrast")]
        
        for name, effect in effects:
            fake_img = apply_fake_effect(original, effect)
            fake_analysis = analyze_authenticity(fake_img)
            fakes.append({
                "name": name,
                "image": img_to_base64(fake_img),
                "score": fake_analysis['authenticity_score']
            })
        
        return jsonify({
            "success": True,
            "original": img_to_base64(original),
            "authenticity_score": analysis['authenticity_score'],
            "analysis": analysis,
            "fakes": fakes
        })
    except Exception as e:
        return jsonify({"success": False, "error": str(e)})

@app.route('/upload', methods=['POST'])
def upload():
    """Analyze uploaded document for authenticity"""
    try:
        file = request.files['file']
        file_bytes = np.frombuffer(file.read(), np.uint8)
        original = cv2.imdecode(file_bytes, cv2.IMREAD_COLOR)
        
        if original is None:
            return jsonify({"success": False, "error": "Invalid image"})
        
        # Resize if too large
        h, w = original.shape[:2]
        if w > 600 or h > 400:
            scale = min(600/w, 400/h)
            original = cv2.resize(original, (int(w*scale), int(h*scale)))
        
        # Analyze the uploaded document
        analysis = analyze_authenticity(original)
        
        fakes = []
        effects = [("Compression Attack", "compression"), ("Noise Attack", "noise"), 
                  ("Blur Attack", "blur"), ("Contrast Attack", "contrast")]
        
        for name, effect in effects:
            fake_img = apply_fake_effect(original, effect)
            fake_analysis = analyze_authenticity(fake_img)
            fakes.append({
                "name": name,
                "image": img_to_base64(fake_img),
                "score": fake_analysis['authenticity_score']
            })
        
        return jsonify({
            "success": True,
            "original": img_to_base64(original),
            "authenticity_score": analysis['authenticity_score'],
            "analysis": analysis,
            "fakes": fakes
        })
    except Exception as e:
        return jsonify({"success": False, "error": str(e)})

if __name__ == '__main__':
    print("Starting Enhanced DocCreator Fake Detection Demo...")
    print("Open browser: http://localhost:5000")
    print("")
    print("Features:")
    print("- Upload Image: Analyze any document for authenticity")
    print("- Create Test Document: Generate a clean authentic document")
    print("- Create Pre-Fake Document: Generate a document that's already tampered with")
    print("")
    app.run(debug=True, port=5000)