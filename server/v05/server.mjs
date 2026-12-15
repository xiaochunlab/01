import {registerNotes,clear,pollNote} from './notes.mjs';
import http from "node:http";
import { URL } from "node:url";
import { createMcpHandler, McpServer } from "@modelcontextprotocol/server";
import { toNodeHandler } from "@modelcontextprotocol/node";
import * as z from "zod/v4";

const PORT = Number(process.env.PORT || 8788);
const { GPT01_TOKEN, DEVICE_TOKEN } = process.env;
if (![GPT01_TOKEN, DEVICE_TOKEN].every(t => /^[a-f0-9]{64}$/.test(t)) || DEVICE_TOKEN === GPT01_TOKEN)
  throw new Error("Provide two different 32-byte hex tokens");

let state = { version: Math.floor(Date.now()/1000), face: -1, updatedAt: Date.now() };
const names = { "-1": "Auto", 0: "Default", 1: "Happy", 2: "Shy", 3: "Sad", 4: "Halloween" };
const faceValues = { auto: -1, normal: 0, happy: 1, shy: 2, sad: 3, halloween: 4 };
const faceNames = { auto: "自动循环", normal: "默认", happy: "开心", shy: "害羞", sad: "伤心", halloween: "万圣节快乐" };

function setFace(face) {
  clear();
  state = { version: state.version + 1, face, updatedAt: Date.now() };
  return state;
}

function send(res, status, type, body) {
  res.writeHead(status, { "content-type": `${type}; charset=utf-8`, "cache-control": "no-store" });
  res.end(body);
}

function authorized(req, url) {
  if (req.headers.origin) return false;
  if (url.pathname === "/api/device/notes") return req.headers.authorization === "Bearer " + DEVICE_TOKEN;
  if (url.pathname === "/api/device/poll")
    return req.headers.authorization === "Bearer " + DEVICE_TOKEN ||
      url.searchParams.get("token") === DEVICE_TOKEN;
  return req.headers.authorization === "Bearer " + GPT01_TOKEN ||
    req.headers["x-internal-auth"] === GPT01_TOKEN;
}

function buildMcpServer() {
  const server = new McpServer({ name: "GPT-01 Cloud Controller", version: "1.0.0" });
  server.registerTool("set_face", {
    title: "切换哥哥一号机表情",
    description: "通过云端控制哥哥一号机屏幕表情。可选自动、默认、开心、害羞、伤心或万圣节。",
    inputSchema: z.object({
      face: z.enum(["auto", "normal", "happy", "shy", "sad", "halloween"])
        .describe("目标表情：auto/normal/happy/shy/sad/halloween"),
    }),
    annotations: { readOnlyHint: false, destructiveHint: false, idempotentHint: false, openWorldHint: false },
  }, async ({ face }) => {
    const value = faceValues[face];
    setFace(value);
    return {
      content: [{ type: "text", text: `已保存一号机的目标表情为“${faceNames[face]}”表情，尚无设备回执。` }],
      structuredContent: { ok: true, face, face_name: faceNames[face], version: state.version },
    };
  });
  registerNotes(server,faceValues,setFace);
  return server;
}

const mcpHandler = createMcpHandler(buildMcpServer, { responseMode: "json" });
const mcpNodeHandler = toNodeHandler(mcpHandler);

const server = http.createServer((req, res) => {
  const url = URL.parse(req.url, "http://localhost");
  if (!url || !authorized(req, url)) return send(res, 401, "text/plain", "Unauthorized");
  if (url.pathname === "/api/device/notes" && req.method === "GET") return pollNote(req,res,state.face);
  if (url.pathname === "/mcp") return void mcpNodeHandler(req, res);
  if (url.pathname === "/api/device/poll" && req.method === "GET")
    return send(res, 200, "text/plain", `${state.version},${state.face}`);
  if (url.pathname === "/api/control" && req.method === "POST") {
    const face = Number(url.searchParams.get("face") || NaN);
    if (!Number.isInteger(face) || face < -1 || face > 4)
      return send(res, 400, "application/json", '{"error":"invalid face"}');
    setFace(face);
    return send(res, 200, "application/json", JSON.stringify({ ok: true, face, name: names[face], version: state.version }));
  }
  send(res, 404, "text/plain", "Not found");
});

server.listen(PORT, "127.0.0.1", () => console.log(`GPT-01 cloud + MCP listening on ${PORT}`));

async function shutdown() {
  await mcpHandler.close();
  server.close(() => process.exit(0));
}
process.on("SIGINT", shutdown);
process.on("SIGTERM", shutdown);

