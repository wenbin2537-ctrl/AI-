from __future__ import annotations
from dataclasses import dataclass
from pathlib import Path
from typing import Optional

from LVGLImage import (
    ColorFormat,
    OutputFormat,
    CompressMethod,
    PNGConverter,
)


@dataclass
class ConvertOptions:
    color_format: ColorFormat = ColorFormat.RGB565
    align: int = 1
    premultiply: bool = False
    compress: CompressMethod = CompressMethod.NONE
    background: Optional[int] = None  # e.g. 0x000000 for RGB background when needed


def convert_bin(raw_png_path: Path, out_dir: Path, options: ConvertOptions) -> Path:
    out_dir.mkdir(parents=True, exist_ok=True)
    converter = PNGConverter(
        files=[str(raw_png_path)],
        cf=options.color_format,
        ofmt=OutputFormat.BIN_FILE,
        odir=str(out_dir),
        background=options.background if options.background is not None else 0x00,
        align=options.align,
        premultiply=options.premultiply,
        compress=options.compress,
        keep_folder=False,
    )
    converter.convert()
    # Output file name mirrors input stem with .bin extension
    return out_dir / f"{raw_png_path.stem}.bin"