from __future__ import annotations
from io import BytesIO
from pathlib import Path
from typing import Tuple
from PIL import Image, ImageOps

from .config import ImgHandlerConfig


def _png_compress_level(quality: int) -> int:
    # Pillow's PNG compress_level is 0..9 (0 fastest/largest, 9 slowest/smallest)
    # Map quality 0..100 to compress_level 9..0 inversely
    q = max(0, min(100, int(quality)))
    return max(0, min(9, 9 - round(q / 100 * 9)))


def preprocess_image(data: bytes, cfg: ImgHandlerConfig) -> Tuple[bytes, str]:
    """Preprocess uploaded image and return PNG bytes and extension.

    - Fix EXIF orientation
    - Normalize mode: RGBA if has alpha, else RGB
    - Resize based on width/height and resize_mode
    - Always output PNG bytes
    """
    with Image.open(BytesIO(data)) as img:
        img = ImageOps.exif_transpose(img)

        # Normalize mode
        has_alpha = img.mode in ("RGBA", "LA") or (img.mode == "P" and "transparency" in img.info)
        img = img.convert("RGBA" if has_alpha else "RGB")

        target_w = cfg.width
        target_h = cfg.height
        mode = (cfg.resize_mode or "center_shrink").lower()

        if target_w and target_h:
            if mode == "stretch":
                img = img.resize((target_w, target_h), Image.Resampling.LANCZOS)
            else:
                # Compute aspect-aware resizing
                src_w, src_h = img.size
                if mode in ("scale", "center_shrink"):
                    scale = min(target_w / src_w, target_h / src_h)
                    new_w = max(1, int(src_w * scale))
                    new_h = max(1, int(src_h * scale))
                    img = img.resize((new_w, new_h), Image.Resampling.LANCZOS)
                    if mode == "center_shrink":
                        # Paste centered on transparent/black background
                        bg_mode = "RGBA" if has_alpha else "RGB"
                        bg = Image.new(bg_mode, (target_w, target_h), (0, 0, 0, 0) if has_alpha else (0, 0, 0))
                        x = (target_w - new_w) // 2
                        y = (target_h - new_h) // 2
                        bg.paste(img, (x, y))
                        img = bg
                elif mode == "crop":
                    # Cover target by scaling max then center crop
                    scale = max(target_w / src_w, target_h / src_h)
                    new_w = max(1, int(src_w * scale))
                    new_h = max(1, int(src_h * scale))
                    img = img.resize((new_w, new_h), Image.Resampling.LANCZOS)
                    left = (new_w - target_w) // 2
                    top = (new_h - target_h) // 2
                    img = img.crop((left, top, left + target_w, top + target_h))

        # Save to PNG
        buf = BytesIO()
        compress_level = _png_compress_level(cfg.quality)
        img.save(buf, format="PNG", optimize=True, compress_level=compress_level)
        return buf.getvalue(), "png"