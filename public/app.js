const vehicles = ["SEDAN", "SUV", "BIKE", "AUTO"];
const state = {
  locations: [],
  selectedVehicle: "SEDAN",
  lastRide: null
};

const el = id => document.getElementById(id);

async function api(path, options = {}) {
  const response = await fetch(path, {
    headers: { "Content-Type": "application/json" },
    ...options
  });
  const data = await response.json();
  if (!response.ok || data.error) {
    throw new Error(data.detail || data.error || "Request failed");
  }
  return data;
}

function populateSelect(select, locations, includeNone = false) {
  select.innerHTML = includeNone ? '<option value="NONE">No extra stop</option>' : "";
  locations.forEach(location => {
    const option = document.createElement("option");
    option.value = location.id;
    option.textContent = location.name;
    select.appendChild(option);
  });
}

function buildVehicleButtons() {
  const grid = el("vehicleGrid");
  grid.innerHTML = "";
  vehicles.forEach(vehicle => {
    const button = document.createElement("button");
    button.type = "button";
    button.className = `vehicle ${vehicle === state.selectedVehicle ? "active" : ""}`;
    button.textContent = vehicle;
    button.addEventListener("click", () => {
      state.selectedVehicle = vehicle;
      buildVehicleButtons();
      simulate("quote");
    });
    grid.appendChild(button);
  });
}

function routeToPoints(path) {
  if (!path.length) return [];
  const minLat = Math.min(...state.locations.map(location => location.lat));
  const maxLat = Math.max(...state.locations.map(location => location.lat));
  const minLng = Math.min(...state.locations.map(location => location.lng));
  const maxLng = Math.max(...state.locations.map(location => location.lng));
  return path.map(location => ({
    x: 10 + ((location.lng - minLng) / (maxLng - minLng || 1)) * 80,
    y: 88 - ((location.lat - minLat) / (maxLat - minLat || 1)) * 76,
    name: location.name
  }));
}

function drawMap(route) {
  const map = el("map");
  const svg = el("routeSvg");
  [...map.querySelectorAll(".pin,.car")].forEach(node => node.remove());

  const points = routeToPoints(route.path || []);
  const linePoints = points.map(point => `${point.x},${point.y}`).join(" ");
  svg.innerHTML = `
    <polyline points="${linePoints}" fill="none" stroke="rgba(200,255,95,.25)" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"></polyline>
    <polyline points="${linePoints}" fill="none" stroke="#c8ff5f" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round" stroke-dasharray="5 5"></polyline>
  `;

  points.forEach((point, index) => {
    const pin = document.createElement("div");
    pin.className = "pin";
    pin.style.left = `${point.x}%`;
    pin.style.top = `${point.y}%`;
    pin.style.animationDelay = `${index * 70}ms`;
    pin.innerHTML = `<div class="pinDot"></div><span>${point.name}</span>`;
    map.appendChild(pin);
  });

  if (points.length) {
    const mid = points[Math.floor(points.length / 2)];
    const car = document.createElement("div");
    car.className = "car";
    car.style.left = `${mid.x}%`;
    car.style.top = `${mid.y}%`;
    car.textContent = "GO";
    map.appendChild(car);
  }
}

function renderDrivers(matches) {
  el("matchCount").textContent = `${matches.length} match${matches.length === 1 ? "" : "es"}`;
  el("driverList").innerHTML = matches.length
    ? matches.map((match, index) => `
      <article class="driverCard" style="animation-delay:${index * 60}ms">
        <strong><span>${match.name}</span><span>${match.etaMinutes} min</span></strong>
        <p>${match.vehicle} from ${match.location} · ${match.status}</p>
      </article>
    `).join("")
    : '<article class="driverCard"><strong>No drivers available</strong><p>Try a different vehicle type.</p></article>';
}

function renderRide(data) {
  const { ride, route, matches } = data;
  state.lastRide = ride;

  el("rideId").textContent = ride.id;
  el("fare").textContent = `Rs ${ride.fare.toFixed(2)}`;
  el("distance").textContent = `${ride.distanceKm.toFixed(2)} km`;
  el("time").textContent = `${ride.timeMinutes} min`;
  el("status").textContent = ride.status;

  const driverLine = ride.driver ? `${ride.driver.name} assigned` : "Waiting for driver acceptance";
  const stopLine = ride.stops.length ? `Stop: ${ride.stops.map(stop => stop.name).join(", ")}` : "No stop added";
  const cancelLine = ride.cancellationFee ? `<br>Cancellation fee: Rs ${ride.cancellationFee.toFixed(2)}` : "";
  el("receipt").innerHTML = `
    <strong>${ride.source} to ${ride.destination}</strong><br>
    ${ride.vehicle} · ${driverLine}<br>
    ${stopLine}${cancelLine}
  `;

  renderDrivers(matches);
  drawMap(route);
}

async function simulate(action = "quote") {
  const payload = {
    source: el("source").value,
    destination: el("destination").value,
    vehicle: state.selectedVehicle,
    stop: el("stop").value,
    action
  };

  if (payload.source === payload.destination) {
    const alternative = state.locations.find(location => location.id !== payload.source);
    payload.destination = alternative?.id || "SAKET";
    el("destination").value = payload.destination;
  }

  el("connectionStatus").textContent = "Syncing backend...";
  const data = await api("/api/simulate", {
    method: "POST",
    body: JSON.stringify(payload)
  });
  renderRide(data);
  el("connectionStatus").textContent = "Backend connected";
}

async function init() {
  try {
    const locationsData = await api("/api/locations");
    state.locations = locationsData.locations;
    populateSelect(el("source"), state.locations);
    populateSelect(el("destination"), state.locations);
    populateSelect(el("stop"), state.locations, true);
    el("source").value = "CP";
    el("destination").value = "SAKET";
    el("stop").value = "KB";
    buildVehicleButtons();

    document.querySelectorAll("[data-action]").forEach(button => {
      button.addEventListener("click", () => simulate(button.dataset.action).catch(showError));
    });
    ["source", "destination", "stop"].forEach(id => {
      el(id).addEventListener("change", () => simulate("quote").catch(showError));
    });

    await simulate("quote");
  } catch (error) {
    showError(error);
  }
}

function showError(error) {
  el("connectionStatus").textContent = "Check backend";
  el("receipt").innerHTML = `<strong>Something needs attention</strong><br>${error.message}`;
}

init();
