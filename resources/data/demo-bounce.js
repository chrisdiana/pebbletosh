// Run this offline bouncing ball, then Stop.
let x = 20; let y = 30; let dx = 2; let dy = 1;
let frame = function() {
  gfx.clear(); gfx.circle(x, y, 7, 5);
  x += dx; y += dy;
  if (x > 120) dx = 0 - dx;
  if (x < 8) dx = 0 - dx;
  if (y > 86) dy = 0 - dy;
  if (y < 8) dy = 0 - dy;
};
gfx.start();
