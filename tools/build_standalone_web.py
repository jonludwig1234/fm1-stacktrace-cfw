#!/usr/bin/env python3
"""Bundle docs/ into a self-contained single-file FM1_Web_Workstation.html.

Inlines K250 presets/zones, chunked K250 PCM banks, and showcase demo songs so
the workstation opens and plays directly over file:// without an HTTP server.
"""
import argparse
import json
import pathlib
import re
import sys


ROOT = pathlib.Path(__file__).resolve().parent.parent
DOCS = ROOT / 'docs'
DEFAULT_OUT = ROOT / 'build' / 'web' / 'FM1_Web_Workstation.html'


def safe_inline_js(text: str) -> str:
    """Prevent embedded JSON/JS payloads from closing their enclosing <script> tag."""
    return text.replace('</script', '<\\/script').replace('</SCRIPT', '<\\/SCRIPT')


def replace_once_regex(src: str, pattern: str, replacement: str, label: str) -> str:
    """Replace one regex match cleanly (callable/literal-safe) or raise a packaging error."""
    out, count = re.subn(pattern, lambda _m: replacement, src, count=0)
    if count != 1:
        raise RuntimeError(f'Expected 1 occurrence of {label}, found {count}')
    return out


def build_standalone_html(out_path: pathlib.Path, quiet: bool = False) -> pathlib.Path:
    """Assemble the standalone HTML bundle at out_path and return its path."""
    html = (DOCS / 'index.html').read_text(encoding='utf-8')
    presets_js = (DOCS / 'k250_presets_and_zones.js').read_text(encoding='utf-8')
    demos_json = json.loads((DOCS / 'k250_demos.json').read_text(encoding='utf-8'))
    user_samples_json = json.loads((DOCS / 'user_samples.json').read_text(encoding='utf-8'))
    manifest_json = json.loads((DOCS / 'k250_chunks' / 'manifest.json').read_text(encoding='utf-8'))

    chunks = {}
    for p in sorted((DOCS / 'k250_chunks').glob('chunk_*.json')):
        idx = int(p.stem.split('_')[1])
        chunks[idx] = json.loads(p.read_text(encoding='utf-8'))

    payload_script = (
        '<script>\n'
        f'window.__FM1_STANDALONE_MANIFEST__ = {safe_inline_js(json.dumps(manifest_json, separators=(",", ":")))};\n'
        f'window.__FM1_STANDALONE_CHUNKS__ = {safe_inline_js(json.dumps(chunks, separators=(",", ":")))};\n'
        f'window.__FM1_STANDALONE_DEMOS__ = {safe_inline_js(json.dumps(demos_json, separators=(",", ":")))};\n'
        f'window.__FM1_STANDALONE_USER_SAMPLES__ = {safe_inline_js(json.dumps(user_samples_json, separators=(",", ":")))};\n'
        '</script>\n'
        '<script>\n'
        f'{safe_inline_js(presets_js)}\n'
        '</script>'
    )

    html = replace_once_regex(
        html,
        r'<script src="k250_presets_and_zones\.js(?:\?v=\d+)?"></script>',
        payload_script,
        'presets script tag',
    )

    m_demo = re.search(
        r"(function loadFullDemos\(\)\s*\{\s*\n\s*if \(FULL_DEMOS\) return Promise\.resolve\(FULL_DEMOS\);\s*\n)(\s*if \(fullDemosPromise\) return fullDemosPromise;\s*\n\s*fullDemosPromise = fetch\('k250_demos\.json(?:\?v=\d+)?'\))",
        html,
    )
    if not m_demo:
        raise RuntimeError('Expected 1 occurrence of loadFullDemos')
    html = html[:m_demo.start()] + (
        m_demo.group(1)
        + "  if (window.__FM1_STANDALONE_DEMOS__) { FULL_DEMOS = window.__FM1_STANDALONE_DEMOS__; return Promise.resolve(FULL_DEMOS); }\n"
        + m_demo.group(2)
    ) + html[m_demo.end():]

    html = replace_once_regex(
        html,
        re.escape("""function initK250Manifest() {
  if (k250ManifestPromise) return k250ManifestPromise;
  k250ManifestPromise = fetch('k250_chunks/manifest.json')"""),
        """function initK250Manifest() {
  if (k250ManifestPromise) return k250ManifestPromise;
  if (window.__FM1_STANDALONE_MANIFEST__) {
    k250ManifestPromise = Promise.resolve(window.__FM1_STANDALONE_MANIFEST__).then(m => {
      window.K250_MANIFEST = m || {};
      fetchK250Chunk(0).catch(() => {});
      return window.K250_MANIFEST;
    });
    return k250ManifestPromise;
  }
  k250ManifestPromise = fetch('k250_chunks/manifest.json')""",
        'initK250Manifest',
    )

    html = replace_once_regex(
        html,
        re.escape("""function fetchK250Chunk(chunkIdx) {
  if (k250RawChunks[chunkIdx]) return Promise.resolve(k250RawChunks[chunkIdx]);
  if (k250ChunkPromises[chunkIdx]) return k250ChunkPromises[chunkIdx];"""),
        """function fetchK250Chunk(chunkIdx) {
  if (k250RawChunks[chunkIdx]) return Promise.resolve(k250RawChunks[chunkIdx]);
  if (window.__FM1_STANDALONE_CHUNKS__ && window.__FM1_STANDALONE_CHUNKS__[chunkIdx]) {
    k250RawChunks[chunkIdx] = window.__FM1_STANDALONE_CHUNKS__[chunkIdx];
    return Promise.resolve(k250RawChunks[chunkIdx]);
  }
  if (k250ChunkPromises[chunkIdx]) return k250ChunkPromises[chunkIdx];""",
        'fetchK250Chunk',
    )

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(html, encoding='utf-8')
    if not quiet:
        print(f'Wrote {out_path} ({out_path.stat().st_size:,} bytes)')
    return out_path


def main() -> int:
    parser = argparse.ArgumentParser(description='Bundle docs/ into standalone FM1_Web_Workstation.html')
    parser.add_argument('-o', '--output', type=pathlib.Path, default=DEFAULT_OUT, help='Output HTML path')
    parser.add_argument('-q', '--quiet', action='store_true', help='Suppress progress output')
    args = parser.parse_args()
    build_standalone_html(args.output.resolve(), quiet=args.quiet)
    return 0


if __name__ == '__main__':
    sys.exit(main())
