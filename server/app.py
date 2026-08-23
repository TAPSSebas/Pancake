from flask import Flask, request, render_template, send_file, Response
from PIL import Image
import os

app = Flask(__name__)

DATA_DIR = "/data"
os.makedirs(DATA_DIR, exist_ok=True)
RAW_PATH = os.path.join(DATA_DIR, "current.raw")
PREVIEW_PATH = os.path.join(DATA_DIR, "current_preview.png")

WIDTH = 800
HEIGHT = 480

# Palette order matters: index in this list = the byte value we send to the device
# 0 = white, 1 = black, 2 = red
PALETTE = [
    (255, 255, 255),  # 0 white
    (0, 0, 0),        # 1 black
    (255, 0, 0),      # 2 red
]


def process_image(img: Image.Image) -> bytes:
    """Resize/letterbox the uploaded image to 800x480 and reduce it to our
    3-color palette using dithering. Returns one byte per pixel (0/1/2)."""
    img = img.convert("RGB")
    img.thumbnail((WIDTH, HEIGHT), Image.LANCZOS)

    canvas = Image.new("RGB", (WIDTH, HEIGHT), (255, 255, 255))
    offset = ((WIDTH - img.width) // 2, (HEIGHT - img.height) // 2)
    canvas.paste(img, offset)

    # Build a palette image PIL can quantize against
    pal_img = Image.new("P", (1, 1))
    flat_palette = []
    for c in PALETTE:
        flat_palette.extend(c)
    flat_palette += [0, 0, 0] * (256 - len(PALETTE))  # PIL requires 256 entries
    pal_img.putpalette(flat_palette)

    quantized = canvas.quantize(palette=pal_img, dither=Image.FLOYDSTEINBERG)

    # Save a normal viewable PNG so the web page can show a preview
    quantized.convert("RGB").save(PREVIEW_PATH)

    # getdata() returns the palette INDEX per pixel when mode is "P" -> exactly
    # the 0/1/2 byte codes we want, in row-major order (matches how the
    # firmware reads the stream: x fastest, then y).
    return bytes(quantized.getdata())


@app.route("/", methods=["GET"])
def index():
    has_image = os.path.exists(PREVIEW_PATH)
    return render_template("index.html", has_image=has_image)


@app.route("/upload", methods=["POST"])
def upload():
    file = request.files.get("image")
    if not file:
        return "No file uploaded", 400
    img = Image.open(file.stream)
    raw = process_image(img)
    with open(RAW_PATH, "wb") as f:
        f.write(raw)
    return "OK", 200


@app.route("/preview.png")
def preview():
    if not os.path.exists(PREVIEW_PATH):
        return "No image yet", 404
    return send_file(PREVIEW_PATH, mimetype="image/png")


@app.route("/api/image/raw")
def api_image_raw():
    """This is the endpoint the e-ink device polls. Returns WIDTH*HEIGHT
    raw bytes, one per pixel, value 0/1/2 for white/black/red."""
    if not os.path.exists(RAW_PATH):
        blank = bytes([0]) * (WIDTH * HEIGHT)
        return Response(blank, mimetype="application/octet-stream")
    return send_file(RAW_PATH, mimetype="application/octet-stream")


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)
