# ASCII STL -> 바닥 z=0, 베드(256x256) 가운데로 옮긴 바이너리 STL.  크기/부피 출력
import sys, struct, numpy as np
src, dst = sys.argv[1], sys.argv[2]
v = []
for line in open(src):
    line = line.strip()
    if line.startswith('vertex'):
        v.append([float(t) for t in line.split()[1:4]])
tri = np.array(v).reshape(-1, 3, 3)
lo, hi = tri.reshape(-1, 3).min(0), tri.reshape(-1, 3).max(0)
tri = tri - np.array([(lo[0] + hi[0]) / 2 - 128, (lo[1] + hi[1]) / 2 - 128, lo[2]])
vol = np.einsum('ij,ij->i', tri[:, 0], np.cross(tri[:, 1], tri[:, 2])).sum() / 6
with open(dst, 'wb') as f:
    f.write(b'roulette'.ljust(80, b' '))
    f.write(struct.pack('<I', len(tri)))
    for t in tri:
        n = np.cross(t[1] - t[0], t[2] - t[0]); l = np.linalg.norm(n); n = n / l if l else n
        f.write(struct.pack('<12fH', *n, *t[0], *t[1], *t[2], 0))
sz = hi - lo
print('size %.1f x %.1f x %.1f mm  vol %.1f cm3  %s' % (sz[0], sz[1], sz[2], abs(vol) / 1000,
      'OK' if max(sz[0], sz[1]) <= 256 and sz[2] <= 256 else 'TOO BIG'))
