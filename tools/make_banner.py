from pathlib import Path


output = Path(__file__).resolve().parents[1] / "docs" / "banner.svg"
output.parent.mkdir(parents=True, exist_ok=True)

svg = '''<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="320" viewBox="0 0 1280 320">
  <defs>
    <linearGradient id="bg" x1="0" y1="0" x2="1" y2="0">
      <stop offset="0" stop-color="#101827"/>
      <stop offset="1" stop-color="#087f78"/>
    </linearGradient>
  </defs>
  <rect width="1280" height="320" rx="18" fill="url(#bg)"/>
  <g fill="none" stroke="#65d5cc" stroke-width="3" opacity=".42">
    <path d="M855 78 L982 55 L1125 112 L1062 205 L905 238 L855 78"/>
    <path d="M982 55 L1062 205 M1125 112 L905 238"/>
  </g>
  <g fill="#e6fffb" stroke="#101827" stroke-width="5">
    <circle cx="855" cy="78" r="13"/><circle cx="982" cy="55" r="13"/>
    <circle cx="1125" cy="112" r="13"/><circle cx="1062" cy="205" r="13"/>
    <circle cx="905" cy="238" r="13"/>
  </g>
  <text x="70" y="150" fill="#ffffff" font-family="Segoe UI,Arial,sans-serif" font-size="58" font-weight="700">Smart Route Finder</text>
  <text x="72" y="205" fill="#d9f4ef" font-family="Segoe UI,Arial,sans-serif" font-size="25">Shortest routes on a road network using graph algorithms</text>
</svg>
'''
output.write_text(svg, encoding="utf-8")
print(output)
