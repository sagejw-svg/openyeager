# Point files

`.PNT` members are raw (encoding flag 0). The ones this game ships are the
vertex lists for meshes. A 28-byte header:

| Offset | Type | Meaning |
| --- | --- | --- |
| `0x00` | 3 bytes | A flag for each of three LODs |
| `0x03` | 1 | Zero |
| `0x04` | 3 × u16 | Vertex-section offsets |
| `0x0A` | 3 × u16 | Edge-section offsets |
| `0x10` | 3 × u16 | Sub-section offsets |
| `0x16` | 6 | Padding |

A vertex is three signed 16-bit coordinates, 6 bytes. The edge section is one
byte per vertex: the parent index, or `0xFF` for a root. This build draws
those parent links as a wire and scales the cloud so its longest side is 12 m
for an aircraft or 18 m for a mission prop. The original unit of a coordinate
is not confirmed here, which is why the scale is normalized instead of trusted.

A mission object whose label matches a `.PNT` basename is placed at that
object's coordinates, on the same feet-to-meters reading as the spawns. If the
label does not match a point file, nothing is drawn for it. The flat field is
still the ground. The original world is not a heightmap in these files.
