# /// script
# requires-python = ">=3.11"
# dependencies = [
#     "numpy",
#     "pillow",
# ]
# ///

# Run with `uv run --with numpy --with pillow script.py`

import sys
import numpy as np
from PIL import Image

input_path = sys.argv[1] if len(sys.argv) > 1 else "tiles.jpg"
output_path = sys.argv[2] if len(sys.argv) > 2 else "tiles_transparent.png"

img = Image.open(input_path).convert("RGBA")
data = np.array(img, dtype=np.float32)

r, g, b = data[:, :, 0], data[:, :, 1], data[:, :, 2]

# 1. Measure magenta dominance (how much R and B exceed G)
magenta_strength = np.minimum(r, b) - g

# 2. Pure magenta background becomes completely transparent
bg_mask = magenta_strength > 110.0
data[bg_mask, 3] = 0

# 3. Semi-transparent anti-aliased edge pixels (keeps spike tips intact)
edge_mask = (magenta_strength > 25.0) & (~bg_mask)
alpha_factor = 1.0 - ((magenta_strength[edge_mask] - 25.0) / 85.0)
data[edge_mask, 3] = np.clip(alpha_factor * 255.0, 0, 255)

# 4. De-fringe all surviving pixels so pink edges turn neutral dark/gray
visible = data[:, :, 3] > 0
spill = visible & (r > g + 10) & (b > g + 10)
data[spill, 0] = np.minimum(data[spill, 0], data[spill, 1])
data[spill, 2] = np.minimum(data[spill, 2], data[spill, 1])

result = Image.fromarray(data.astype(np.uint8), "RGBA")
result.save(output_path, "PNG")
print(f"Saved clean transparent PNG to {output_path}")
