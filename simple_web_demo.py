#!/usr/bin/env python3
"""
Simple Web-based DocCreator Demo (Windows-compatible)
"""

from flask import Flask, render_template_string, request, jsonify
import cv2
import numpy as np
import os
import base64

app = Flask(__name__)

# Simple HTML template without emojis
HTML_TEMPLATE = """
<!DOCTYPE html>
<html>
<head>
    <title>DocCreator Demo</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 40px; background: #f5f5f5; }
        .container { max-width: 1000px; margin: 0 auto; background: white; padding: 30px; border-radius: 10px; }
        h1 { color: #333; text-align: center; }
        .upload-area { border: 2px dashed #ccc; padding: 40px; text-align: center; margin: 20px 0; }
        button { background: #007bff; color: white; border: none; padding: 10px 20px; border-radius: 5px; cursor: pointer; margin: 5px; }
        button:hover { background: #0056b3; }
        .results { margin-top: 30px; }
        .fake-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(250px, 1fr)); gap: 20px; margin-top: 20px; }
        .fake-item { border: 1px solid #ddd; padding: 15px; border-radius: 5px; background: #fafafa; }
        .fake-item img { width: 100%; height: auto; }
        .score { padding: 5px 10px; border-radius: 15px; font-weight: bold; }
        .score-low { background: #d4edda; color: #155724; }
        .score-high { background: #f8d7da; color: #721c24; }
    </style>
</head>
<body>
    <div class="container">
        <h1>DocCreator - Fake Document Detection Demo</h1>
        
        <div class="upload-area">
            <h3>Upload Document or Create Test</h3>
            <input type="file" id="fileInput" accept="image/*" style="display: none;">
            <button onclick="document.getElementById('fileInput').click()">Upload Image</button>
            <button onclick="createTest()">Create Test Document</button>
        </div>
        
        <div id="loading" style="display: none; text-align: center;">
            <p>Processing...</p>
        </div>
        
        <div id="results" style="display: none;">
            <h2>Results</h2>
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
                } else {
                    alert('Error: ' + data.error);
                }
            });
        }

        function showResults(data) {
            let html = '<h3>Original Document</h3>';
            html += '<img src="' + data.original + '" style="max-width: 300px;"><br>';
            html += 'Suspicious Score: <span class="score score-low">' + data.original_score + '</span>';
            
            html += '<h3>Fake Documents</h3><div class="fake-grid">';
            data.fakes.forEach(fake => {
                html += '<div class="fake-item">';
                html += '<h4>' + fake.name + '</h4>';
                html += '<img src="' + fake.image + '">';
                html += '<p>Score: <span class="score ' + (fake.score > 0.5 ? 'score-high' : 'score-low') + '">' + fake.score + '</span></p>';
                html += '</div>';
            });
            html += '</div>';
            
            document.getElementById('content').innerHTML = html;
            document.getElementById('results').style.display = 'block';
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
    """Create a simple test document"""
    img = np.ones((300, 400, 3), dtype=np.uint8) * 255
    
    # Add title
    cv2.rectangle(img, (20, 20), (380, 50), (0, 0, 0), -1)
    cv2.rectangle(img, (25, 25), (375, 45), (255, 255, 255), -1)
    
    # Add text blocks
    for i in range(4):
        y = 70 + i * 40
        cv2.rectangle(img, (20, y), (350, y + 15), (0, 0, 0), -1)
        cv2.rectangle(img, (20, y + 20), (300, y + 30), (0, 0, 0), -1)
    
    return img

def apply_fake_effect(img, effect_type):
    """Apply simple fake effects"""
    if effect_type == "compression":
        _, encoded = cv2.imencode('.jpg', img, [cv2.IMWRITE_JPEG_QUALITY, 30])
        return cv2.imdecode(encoded, cv2.IMREAD_COLOR)
    elif effect_type == "noise":
        noise = np.random.normal(0, 25, img.shape).astype(np.uint8)
        return cv2.add(img, noise)
    elif effect_type == "blur":
        return cv2.GaussianBlur(img, (5, 5), 0)
    return img

def analyze_image(img):
    """Simple analysis"""
    gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
    noise = cv2.Laplacian(gray, cv2.CV_64F).var()
    return round(min(1.0, noise / 1000), 3)

@app.route('/')
def index():
    return render_template_string(HTML_TEMPLATE)

@app.route('/test')
def test():
    try:
        original = create_test_image()
        original_score = analyze_image(original)
        
        fakes = []
        effects = [("Compression", "compression"), ("Noise", "noise"), ("Blur", "blur")]
        
        for name, effect in effects:
            fake_img = apply_fake_effect(original, effect)
            fake_score = analyze_image(fake_img)
            fakes.append({
                "name": name,
                "image": img_to_base64(fake_img),
                "score": fake_score
            })
        
        return jsonify({
            "success": True,
            "original": img_to_base64(original),
            "original_score": original_score,
            "fakes": fakes
        })
    except Exception as e:
        return jsonify({"success": False, "error": str(e)})

@app.route('/upload', methods=['POST'])
def upload():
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
        
        original_score = analyze_image(original)
        
        fakes = []
        effects = [("Compression", "compression"), ("Noise", "noise"), ("Blur", "blur")]
        
        for name, effect in effects:
            fake_img = apply_fake_effect(original, effect)
            fake_score = analyze_image(fake_img)
            fakes.append({
                "name": name,
                "image": img_to_base64(fake_img),
                "score": fake_score
            })
        
        return jsonify({
            "success": True,
            "original": img_to_base64(original),
            "original_score": original_score,
            "fakes": fakes
        })
    except Exception as e:
        return jsonify({"success": False, "error": str(e)})

if __name__ == '__main__':
    print("Starting Simple DocCreator Demo...")
    print("Open browser: http://localhost:5000")
    app.run(debug=True, port=5000)