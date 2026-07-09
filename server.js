const http = require("http");
const fs = require("fs");
const path = require("path");
const { spawn } = require("child_process");

const root = __dirname;
const publicDir = path.join(root, "public");
const binaryPath = process.env.CPP_BINARY || path.join(root, "UberRidePlatform.exe");
const port = Number(process.env.PORT || 5173);

const mimeTypes = {
  ".html": "text/html; charset=utf-8",
  ".css": "text/css; charset=utf-8",
  ".js": "text/javascript; charset=utf-8",
  ".json": "application/json; charset=utf-8",
  ".svg": "image/svg+xml; charset=utf-8"
};

function sendJson(res, status, payload) {
  res.writeHead(status, { "Content-Type": "application/json; charset=utf-8" });
  res.end(JSON.stringify(payload));
}

function runBackend(args, res) {
  if (!fs.existsSync(binaryPath)) {
    sendJson(res, 500, {
      error: "C++ backend binary not found",
      detail: `Expected ${binaryPath}. Run npm run build:cpp first.`
    });
    return;
  }

  const child = spawn(binaryPath, ["--api", ...args], { cwd: root });
  let stdout = "";
  let stderr = "";

  child.stdout.on("data", chunk => {
    stdout += chunk.toString();
  });
  child.stderr.on("data", chunk => {
    stderr += chunk.toString();
  });
  child.on("error", error => {
    sendJson(res, 500, { error: "Failed to start C++ backend", detail: error.message });
  });
  child.on("close", code => {
    if (code !== 0) {
      sendJson(res, 500, { error: "C++ backend returned an error", detail: stderr || stdout });
      return;
    }
    try {
      sendJson(res, 200, JSON.parse(stdout));
    } catch (error) {
      sendJson(res, 500, {
        error: "C++ backend returned invalid JSON",
        detail: stdout,
        parseError: error.message
      });
    }
  });
}

function readRequestBody(req) {
  return new Promise((resolve, reject) => {
    let body = "";
    req.on("data", chunk => {
      body += chunk.toString();
      if (body.length > 1e6) {
        req.destroy();
        reject(new Error("Request body too large"));
      }
    });
    req.on("end", () => resolve(body));
    req.on("error", reject);
  });
}

function serveStatic(req, res) {
  const requestPath = decodeURIComponent(req.url.split("?")[0]);
  const filePath = path.normalize(path.join(publicDir, requestPath === "/" ? "index.html" : requestPath));

  if (!filePath.startsWith(publicDir)) {
    res.writeHead(403);
    res.end("Forbidden");
    return;
  }

  fs.readFile(filePath, (error, content) => {
    if (error) {
      res.writeHead(404);
      res.end("Not found");
      return;
    }
    res.writeHead(200, { "Content-Type": mimeTypes[path.extname(filePath)] || "application/octet-stream" });
    res.end(content);
  });
}

const server = http.createServer(async (req, res) => {
  try {
    if (req.url === "/api/locations") {
      runBackend(["locations"], res);
      return;
    }

    if (req.url === "/api/drivers") {
      runBackend(["drivers"], res);
      return;
    }

    if (req.url === "/api/simulate" && req.method === "POST") {
      const body = await readRequestBody(req);
      const data = JSON.parse(body || "{}");
      runBackend([
        "simulate",
        data.source || "CP",
        data.destination || "SAKET",
        data.vehicle || "SEDAN",
        data.stop || "NONE",
        data.action || "quote"
      ], res);
      return;
    }

    serveStatic(req, res);
  } catch (error) {
    sendJson(res, 500, { error: "Server error", detail: error.message });
  }
});

server.listen(port, () => {
  console.log(`Uber Ride Platform web app running at http://localhost:${port}`);
  console.log(`Using C++ backend: ${binaryPath}`);
});

server.on("error", error => {
  if (error.code === "EADDRINUSE") {
    console.error(`Port ${port} is already in use.`);
    console.error(`The app may already be running at http://localhost:${port}`);
    console.error("Stop the existing Node process or start with a different port, for example: $env:PORT=5174; npm start");
    process.exit(1);
  }

  console.error(error);
  process.exit(1);
});
