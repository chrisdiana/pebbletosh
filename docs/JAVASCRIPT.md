# JavaScript and graphics

The offline JavaScript engine, examples, graphics API, and execution limits.

[Documentation index](README.md) · [Project overview](../README.md)

## Language and execution

The embedded [Cesanta Elk 3.0 engine](https://github.com/cesanta/elk) supports a small ES6 subset: `let`, function expressions, objects, `if/else`, `for`, strict equality, arithmetic and strings. End statements with semicolons. Arrays, `while`, `var`, `const`, classes, exceptions, browser/Node APIs and Python are unsupported. Declare object properties before assigning them.

```js
let total = 0;
for (let i = 1; i <= 5; i++) { total += i; }
console.log('Total:', total);
```

## Runtime limits

Each run has an **8 KB engine heap**, **5,000 parser operations per top-level statement**, a **2,800-byte embedded evaluator stack allowance**, and **1,023 output bytes** with a truncation notice. One bounded statement runs per timer tick; over-budget statements fail rather than hang. Stop prevents later statements. Every Run starts a fresh context; scripts have no host file or network access.

## Graphics API

**New… → Graphics example** opens existing `Bounce.js` unchanged, or creates the editable example if a text slot is free. Run it to animate an offline bouncing ball. `gfx.clear(color=0)`, `gfx.rect(x,y,w,h,color=1)`, `gfx.circle(x,y,r,color=1)`, `gfx.line(x1,y1,x2,y2,color=1)` and `gfx.text(x,y,text,color=1)` draw into a clipped **128 × 96** canvas. Coordinates are bounded to −256…256; sizes/radii to 0…256. Up to **32 commands** are retained, including Clear; clear each frame to replace the scene. `let frame = function() { ... }; gfx.start();` animates around ten frames per second; `gfx.stop()` ends it. Stop keeps the final scene. Editing, changing apps/files or leaving the watchapp cancels animation. Errors replace the scene with their message.

Graphics use Paint's indices: 0 white, 1 black, 2–4 grays, 5 red, 6 orange, 7 yellow, 8 green, 9 blue, 10 purple. The small graphics font supports uppercase-displayed letters, digits, spaces, period, colon and hyphen, up to 23 characters per command; other characters display `?`.
