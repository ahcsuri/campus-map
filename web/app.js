import { campusMap } from './map.js';

const el = id => document.getElementById(id);
const number = value => value.toLocaleString('en-US');
const text = (id, value) => { el(id).textContent = value; };
const [data, layers] = await Promise.all(['campus','map'].map(async name =>
  (await fetch('/' + name + '.json')).json()));
const { places, points, edges } = data;
const place = v => places.find(p => p.vertex === v);
const state = {
  start: places[0].vertex, goal: places[3].vertex, route: null,
  lab: false, edit: false, closed: new Set(), avoid: false, count: 0
};
const map = campusMap(data, layers, state, toggleClosure, choose);
let request = 0, timer;

for (const id of ['start','goal']) {
  for (const p of [...places].sort((a,b) => a.name.localeCompare(b.name))) {
    el(id).add(new Option(p.name,p.vertex));
  }
  el(id).onchange = () => choose(id,Number(el(id).value));
}
// Map clicks and dropdowns use the same code to set either endpoint.
function choose(id, vertex) {
  state[id] = vertex;
  if (state.lab) view(false);
  calculate();
}

el('swap').onclick = () => {
  [state.start,state.goal] = [state.goal,state.start];
  calculate();
};
el('stairs').onchange = () => {
  state.avoid = el('stairs').checked;
  calculate();
};
// In edit mode, clicking a walkway closes or reopens it.
function edit(on) {
  state.edit = on;
  el('closures').setAttribute('aria-pressed',on);
  el('editHint').hidden = !on;
  map.draw();
}
el('closures').onclick = () => edit(!state.edit);
el('done').onclick = () => edit(false);
function toggleClosure(id) {
  if (state.closed.has(id)) state.closed.delete(id);
  else state.closed.add(id);
  calculate(false);
}
el('reset').onclick = () => {
  state.closed.clear();
  edit(false);
  calculate();
};

// Request a route and ignore older replies if the selections change.
async function calculate(fit=true) {
  const current = ++request;
  pause();
  for (const id of ['start','goal']) el(id).value = state[id];
  el('reset').hidden = !state.closed.size;
  text('reset','Reopen all closed paths (' + state.closed.size + ')');
  el('labTab').disabled = el('compare').disabled = true;
  const params = new URLSearchParams({
    start: state.start, goal: state.goal, stairs: state.avoid ? 'avoid' : 'allow',
    closed: [...state.closed].join(',')
  });
  try {
    const response = await fetch('/route?' + params);
    if (!response.ok) throw new Error('Route failed');
    const route = await response.json();
    if (current !== request) return;
    if (route.pending) {
      state.route = null;
      el('stepsPanel').hidden = true;
      text('summary','Map preview. Routing is still in progress.');
      if (fit) map.fit();
      else map.draw();
      return;
    }
    state.route = route;
    state.count = route.settled.length;
    el('stepsPanel').hidden = !route.path.length;
    if (!route.path.length) {
      text('summary','No path found. Reopen a walkway or change the stair filter.');
    } else {
      const meters = route.centimeters / 100;
      const minutes = Math.ceil(meters / 80);
      el('summary').innerHTML = '<div class="estimate"><svg><use href="#walk"/></svg><strong>' +
        minutes + ' min</strong><span></span>' + number(Math.round(meters)) +
        ' m</div><small>' + (meters ? 'Shortest walk · Estimated at 80 m/min' : 'Already at your destination') + '</small>';
      itinerary(route.path);
    }
    fillLab(route);
    el('labTab').disabled = el('compare').disabled = false;
    if (fit) map.fit();
    else map.draw();
  } catch (error) {
    if (current !== request) return;
    console.error(error);
    state.route = null;
    el('stepsPanel').hidden = true;
    text('summary','Could not calculate a route. Check the local server and C++ build.');
    map.draw();
  }
}

// Landmarks describe the path. They never insert extra stops into the search.
function itinerary(path) {
  const total = [0];
  for (let i=1; i<path.length; ++i) {
    const u = path[i-1], v = path[i];
    const edge = edges.find(([a,b]) => (a===u && b===v) || (a===v && b===u));
    total.push(total[i-1]+edge[2]);
  }
  const nearby = [];
  for (const p of places) {
    if (p.vertex === state.start || p.vertex === state.goal) continue;
    const distances = path.map(v => Math.hypot(points[v][0]-p.center[0],points[v][1]-p.center[1]));
    const closest = Math.min(...distances);
    const cm = total[distances.indexOf(closest)];
    if (closest <= 47 && cm > 5500 && total.at(-1)-cm > 5500) nearby.push({p,cm});
  }
  el('steps').replaceChildren();
  // Each distance is measured from the start of the walk.
  function row(name, cm, letter) {
    const li = document.createElement('li');
    const dot = document.createElement(letter ? 'span' : 'i');
    dot.className = letter ? 'badge ' + letter.toLowerCase() : '';
    dot.textContent = letter || '';
    const distance = document.createElement('small');
    distance.textContent = number(Math.round(cm/100)) + ' m';
    li.append(dot,name,distance);
    el('steps').append(li);
  }
  row(place(state.start).name,0,'A');
  let last = 0;
  for (const stop of nearby.sort((a,b) => a.cm-b.cm)) {
    if (stop.cm-last < 7500) continue;
    row('Near ' + stop.p.name,stop.cm);
    last = stop.cm;
  }
  if (path.length > 1) row(place(state.goal).name,total.at(-1),'B');
}

// Show both search times and set up the replay slider.
function fillLab(r) {
  text('pair',place(state.start).name + ' → ' + place(state.goal).name);
  const time = us => us < 1000 ? us.toFixed(1) + ' µs' : (us/1000).toFixed(2) + ' ms';
  el('metrics').innerHTML =
    '<div>Vertex scan<b>' + time(r.scanUs) + '</b><small>' + number(r.scanVisits) + ' vertex checks</small></div>' +
    '<div>Binary min-heap<b>' + time(r.heapUs) + '</b><small>' + number(r.updates) +
    ' inserts or decreases · ' + number(r.settled.length) + ' removals</small></div>';
  el('progress').max = r.settled.length;
  progress(r.settled.length);
}

// Switch between planning a walk and comparing the searches.
function view(lab) {
  pause();
  state.lab = lab;
  el('lab').hidden = !lab;
  el('plan').hidden = lab;
  el('planTab').setAttribute('aria-pressed',!lab);
  el('labTab').setAttribute('aria-pressed',lab);
  document.querySelector('aside').scrollTop = 0;
  edit(false);
  if (state.route) progress(state.route.settled.length);
}
el('compare').onclick = el('labTab').onclick = () => view(true);
el('planTab').onclick = () => view(false);

// Replay the search up to the first n settled vertices.
function progress(n) {
  state.count = n;
  el('progress').value = n;
  text('counts',number(n) + ' of ' + number(state.route.settled.length) +
    ' vertices settled · ' + number(points.length) + ' in graph');
  map.draw();
}
function pause() {
  clearInterval(timer);
  timer = null;
  text('play','Play');
}
el('progress').oninput = () => {
  pause();
  progress(Number(el('progress').value));
};
el('play').onclick = () => {
  if (timer) return pause();
  const total = state.route.settled.length;
  if (state.count === total) progress(0);
  text('play','Pause');
  timer = setInterval(() => {
    progress(Math.min(total,state.count + Math.ceil(total/100)));
    if (state.count === total) pause();
  },50);
};
calculate();
