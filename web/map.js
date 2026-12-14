// Canvas draws the saved map in local meters. All routing runs in C++.
const el = id => document.getElementById(id);
const canvas = document.querySelector('canvas');
const ctx = canvas.getContext('2d');
const limit = (n, low, high) => Math.max(low, Math.min(n, high));
const line = points => {
  const shape = new Path2D();
  shape.moveTo(...points[0]);
  for (const p of points.slice(1)) shape.lineTo(...p);
  return shape;
};

// Build the map shapes once so we can reuse them when panning or zooming.
export function campusMap(data, layers, state, changeClosure, choose) {
  const { points, edges, places } = data;
  const paths = {};
  for (const [kind, shapes] of Object.entries(layers)) {
    paths[kind] = new Path2D();
    for (const coords of shapes) paths[kind].addPath(line(coords));
  }
  paths.walk = new Path2D();
  paths.steps = new Path2D();
  for (const [a,b,,stairs] of edges) {
    const shape = line([points[a], points[b]]);
    paths.walk.addPath(shape);
    if (stairs) paths.steps.addPath(shape);
  }

  let w, h, cx, cy, scale, drag;
  // Convert campus coordinates in meters to pixels on the canvas.
  const screen = ([x,y]) => [w/2 + (x-cx)*scale, h/2 + (y-cy)*scale];
  const popup = el('popup');
  let labels = [];

  // Keep both endpoints in view even before we have a route.
  function fit() {
    const vertices = state.route?.path.length ? state.route.path : [state.start, state.goal];
    const x = vertices.map(v => points[v][0]), y = vertices.map(v => points[v][1]);
    cx = (Math.max(...x) + Math.min(...x))/2;
    cy = (Math.max(...y) + Math.min(...y))/2;
    scale = limit(Math.min((w-130)/Math.max(110,Math.max(...x)-Math.min(...x)),
                           (h-152)/Math.max(120,Math.max(...y)-Math.min(...y))), .18, 2.15);
    draw();
  }

  function resize() {
    w = canvas.clientWidth;
    h = canvas.clientHeight;
    canvas.width = w * devicePixelRatio;
    canvas.height = h * devicePixelRatio;
    fit();
  }

  // Draw all the shapes in one background layer.
  function paint(kind, fill, stroke, width) {
    const shape = paths[kind];
    if (!shape) return;
    if (fill) { ctx.fillStyle = fill; ctx.fill(shape); }
    if (stroke) {
      ctx.strokeStyle = stroke;
      ctx.lineWidth = width;
      ctx.stroke(shape);
    }
  }

  function draw() {
    if (!w || !h) return;
    popup.hidden = true;
    ctx.setTransform(devicePixelRatio,0,0,devicePixelRatio,0,0);
    ctx.fillStyle = '#eef1e8';
    ctx.fillRect(0,0,w,h);
    ctx.lineJoin = ctx.lineCap = 'round';
    ctx.save();
    ctx.translate(w/2,h/2);
    ctx.scale(scale,scale);
    ctx.translate(-cx,-cy);
    paint('parking','#e0e4e5');
    paint('lawn','#cee6c4');
    paint('field','#b6dbbb','#a2cfa9',1);
    paint('woods','#b3d6b1');
    paint('water','#abdced');
    paint('plaza','#e5e4df');
    paint('road',null,'#d7dcda',10);
    paint('drive',null,'#fafaf7',4.5);
    paint('road',null,'#ffffff',8);
    ctx.save();
    ctx.translate(0,2);
    paint('building','#bec5ca','#bdc6cb',1);
    ctx.restore();
    paint('building','#dbdfe4','#b1bdc8',.8);
    paint('walk',null,state.edit ? '#6c8bad' : '#c5ccc2',Math.max(3.3,2/scale));
    paint('walk',null,state.edit ? '#ccdeff' : '#fffefa',Math.max(2.3,1.2/scale));
    ctx.setLineDash([.6,1.5]);
    paint('steps',null,state.avoid ? '#cb5437' : '#9d9b8f',2.6);
    ctx.setLineDash([]);
    ctx.restore();

    const route = state.route;
    if (route && state.lab) {
      ctx.fillStyle = '#208597a6';
      for (const v of route.settled.slice(0,state.count)) {
        ctx.beginPath();
        ctx.arc(...screen(points[v]),3.2,0,2*Math.PI);
        ctx.fill();
      }
    }
    const showPath = route?.path.length > 1 && (!state.lab || state.count === route.settled.length);
    if (showPath) {
      const coords = route.path.map(v => screen(points[v]));
      const shape = line(coords);
      ctx.strokeStyle = '#ffffff';
      ctx.lineWidth = 10;
      ctx.stroke(shape);
      ctx.strokeStyle = '#155cea';
      ctx.lineWidth = 6;
      ctx.stroke(shape);
      // Space direction arrows by screen distance, independent of graph density.
      let next = 48;
      for (let i=1; i<coords.length; ++i) {
        const [x,y] = coords[i-1], dx = coords[i][0]-x, dy = coords[i][1]-y;
        const length = Math.hypot(dx,dy);
        while (next < length) {
          ctx.save();
          ctx.translate(x+dx*next/length,y+dy*next/length);
          ctx.rotate(Math.atan2(dy,dx));
          ctx.strokeStyle = 'white';
          ctx.lineWidth = 1.8;
          ctx.stroke(line([[-2,-2.6],[1,0],[-2,2.6]]));
          ctx.restore();
          next += 86;
        }
        next -= length;
      }
    }
    for (const id of state.closed) {
      const [a,b] = edges[id], [x,y] = screen(points[a]), [u,v] = screen(points[b]);
      ctx.lineWidth = 5;
      ctx.strokeStyle = '#d34326';
      ctx.stroke(line([[x,y],[u,v]]));
      ctx.lineWidth = 3;
      const mx = (x+u)/2, my = (y+v)/2;
      ctx.stroke(line([[mx-5,my-5],[mx+5,my+5]]));
      ctx.stroke(line([[mx-5,my+5],[mx+5,my-5]]));
    }
    labels = [];
    const start = places.find(p => p.vertex === state.start);
    const goal = places.find(p => p.vertex === state.goal);
    marker(start, start === goal ? 'A/B' : 'A', '#1258d6');
    if (start !== goal) marker(goal,'B','#d9511d');
    if (!state.edit) {
      for (const place of places) {
        if (place !== start && place !== goal) label(place);
      }
    }
    const meters = [5,10,20,50,100,200,500].find(n => n*scale >= 48) || 500;
    el('scale').style.width = meters * scale + 'px';
    el('scale').textContent = meters + ' m';
  }

  // Put the pin on the walkway where the route starts or ends.
  function marker(place, letter, color) {
    const [x,y] = screen(points[place.vertex]);
    const side = letter === 'B' ? -1 : 1;
    const my = y + side * 24;
    ctx.fillStyle = color;
    ctx.beginPath();
    ctx.arc(x,my,16,0,Math.PI*2);
    ctx.lineWidth = 3;
    ctx.strokeStyle = 'white';
    ctx.stroke();
    ctx.fill();
    ctx.fill(line([[x-8,my-side*12],[x,y],[x+8,my-side*12]]));
    ctx.fillStyle = 'white';
    ctx.font = 'bold 14px Segoe UI, sans-serif';
    ctx.textAlign = 'center';
    ctx.fillText(letter,x,my+5);
    ctx.font = 'bold 13px Segoe UI, sans-serif';
    const width = ctx.measureText(place.name).width + 20;
    let left = x+width+30 < w ? x+21 : x-21-width;
    let top = my-14;
    if (left < 0 && x >= 0 && x <= w) {
      left = limit(x-width/2,4,w-width-4);
      top = my + side*33 - 14;
    }
    ctx.fillStyle = 'white';
    ctx.shadowColor = '#20355444';
    ctx.shadowBlur = 7;
    ctx.beginPath();
    ctx.roundRect(left,top,width,28,8);
    ctx.fill();
    ctx.shadowBlur = 0;
    ctx.fillStyle = '#15345a';
    ctx.fillText(place.name,left+width/2,top+18.5);
    labels.push({x:Math.min(left,x-18),y:Math.min(my-20,top),r:Math.max(x+18,left+width),
                 b:Math.max(my+20,top+28),place});
  }

  // Skip names that would overlap another label or go off screen.
  function label(place) {
    const [px,py] = screen(place.center);
    const quad = place.name === 'The Quad';
    ctx.font = (quad ? 'italic 600 15px' : '600 12px') + ' Segoe UI, sans-serif';
    const half = ctx.measureText(place.name).width/2;
    const x = px-half-6, r = px+half+6, y = py-14, b = py+15;
    if (x < 2 || r > w-2 || y < 2 || b > h-15) return;
    if (labels.some(l => x<l.r && r>l.x && y<l.b && b>l.y)) return;
    labels.push({x,y,r,b,place});
    ctx.textAlign = 'center';
    ctx.lineWidth = 3.5;
    ctx.strokeStyle = '#ffffffed';
    ctx.strokeText(place.name,px,py+4);
    ctx.fillStyle = quad ? '#397147' : '#435772';
    ctx.fillText(place.name,px,py+4);
  }

  // Pick the closest walkway within 13 pixels of the click.
  function nearestEdge(x,y) {
    let best = 13, index = -1;
    edges.forEach(([a,b],i) => {
      const [ax,ay] = screen(points[a]), [bx,by] = screen(points[b]);
      const dx = bx-ax, dy = by-ay;
      const t = limit(((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy || 1), 0, 1);
      const dist = Math.hypot(x-ax-t*dx,y-ay-t*dy);
      if (dist < best) { best = dist; index = i; }
    });
    return index;
  }

  // Check which label is under the pointer.
  const hit = (x,y) => labels.find(l => x>=l.x && x<=l.r && y>=l.y && y<=l.b);
  canvas.onpointerdown = e => {
    popup.hidden = true;
    drag = {x:e.offsetX, y:e.offsetY, cx, cy};
    canvas.setPointerCapture(e.pointerId);
  };
  canvas.onpointermove = e => {
    const x = e.offsetX, y = e.offsetY;
    if (drag) {
      cx = drag.cx - (x-drag.x)/scale;
      cy = drag.cy - (y-drag.y)/scale;
      canvas.style.cursor = 'grabbing';
      draw();
    } else canvas.style.cursor = state.edit ? 'crosshair' : hit(x,y) ? 'pointer' : 'grab';
  };
  canvas.onpointercancel = () => { drag = null; };
  canvas.onpointerup = e => {
    const x = e.offsetX, y = e.offsetY;
    const click = drag && Math.hypot(x-drag.x,y-drag.y) < 6;
    drag = null;
    if (!click) return;
    if (state.edit) {
      const id = nearestEdge(x,y);
      if (id >= 0) changeClosure(id);
      return;
    }
    const target = hit(x,y);
    if (!target) return;
    const place = target.place;
    popup.hidden = false;
    popup.querySelector('strong').textContent = place.name;
    popup.style.left = limit(x-103,5,w-211) + 'px';
    popup.style.top = limit(y-96,5,h-96) + 'px';
    el('from').onclick = () => choose('start',place.vertex);
    el('to').onclick = () => choose('goal',place.vertex);
  };

  // Keep the spot under the cursor in place while zooming.
  function zoom(multiplier, x=w/2, y=h/2) {
    const next = limit(scale*multiplier,.16,8);
    cx += (x-w/2)*(1/scale-1/next);
    cy += (y-h/2)*(1/scale-1/next);
    scale = next;
    draw();
  }
  canvas.onwheel = e => {
    e.preventDefault();
    zoom(e.deltaY < 0 ? 1.18 : 1/1.18,e.offsetX,e.offsetY);
  };
  el('plus').onclick = () => zoom(1.4);
  el('minus').onclick = () => zoom(1/1.4);
  el('fitRoute').onclick = fit;
  new ResizeObserver(resize).observe(canvas);
  return { draw, fit };
}
