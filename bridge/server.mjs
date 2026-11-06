import { createServer } from "node:http";
import {
  createMcpHandler,
  McpServer,
} from "@modelcontextprotocol/server";
import {
  localhostHostValidation,
  localhostOriginValidation,
  toNodeHandler,
} from "@modelcontextprotocol/node";
import * as z from "zod/v4";

const PORT = 8787;

// XU01_URL is the current name. GPT01_URL remains supported for compatibility.
const ROBOT_BASE_URL =
  process.env.XU01_URL ||
  process.env.GPT01_URL ||
  "http://gpt-01.local";

const FACE_VALUES = {
  auto: -1,
  normal: 0,
  happy: 1,
  shy: 2,
  sad: 3,
};

const FACE_NAMES = {
  auto: "自动循环",
  normal: "默认",
  happy: "开心",
  shy: "害羞",
  sad: "伤心",
};

async function sendFaceToRobot(face) {
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 5000);

  try {
    const url = new URL("/face", ROBOT_BASE_URL);
    url.searchParams.set("value", String(FACE_VALUES[face]));

    const response = await fetch(url, {
      method: "GET",
      redirect: "follow",
      signal: controller.signal,
    });

    if (!response.ok) {
      throw new Error(`机器人返回 HTTP ${response.status}`);
    }

    return `XU-01 已切换为“${FACE_NAMES[face]}”表情。`;
  } finally {
    clearTimeout(timeout);
  }
}

function buildMcpServer() {
  const server = new McpServer({
    name: "XU-01 Face Controller",
    version: "0.1.0",
  });

  server.registerTool(
    "set_face",
    {
      title: "切换 XU-01 表情",
      description:
        "通过家庭局域网控制 XU-01 屏幕表情。可选自动、默认、开心、害羞或伤心。",
      inputSchema: z.object({
        face: z
          .enum(["auto", "normal", "happy", "shy", "sad"])
          .describe("目标表情：auto/normal/happy/shy/sad"),
      }),
      annotations: {
        readOnlyHint: false,
        destructiveHint: false,
        idempotentHint: true,
        openWorldHint: false,
      },
    },
    async ({ face }) => {
      try {
        const message = await sendFaceToRobot(face);
        return {
          content: [{ type: "text", text: message }],
          structuredContent: {
            ok: true,
            face,
            face_name: FACE_NAMES[face],
          },
        };
      } catch (error) {
        const detail =
          error?.name === "AbortError"
            ? "连接机器人超时"
            : error?.message || String(error);

        return {
          isError: true,
          content: [
            {
              type: "text",
              text:
                `没有联系到 XU-01：${detail}。` +
                "请确认机器人与电脑处于同一个 Wi-Fi，并且控制网页可以打开。",
            },
          ],
          structuredContent: { ok: false, face, error: detail },
        };
      }
    },
  );

  return server;
}

const handler = createMcpHandler(buildMcpServer, { responseMode: "json" });
const nodeHandler = toNodeHandler(handler);
const validateHost = localhostHostValidation();
const validateOrigin = localhostOriginValidation();

const httpServer = createServer((req, res) => {
  if (req.url === "/health") {
    res.writeHead(200, { "content-type": "application/json; charset=utf-8" });
    res.end(JSON.stringify({ ok: true, robot: ROBOT_BASE_URL }));
    return;
  }

  if (!validateHost(req, res) || !validateOrigin(req, res)) return;
  void nodeHandler(req, res);
});

httpServer.listen(PORT, "127.0.0.1", () => {
  console.log("");
  console.log("==============================================");
  console.log(" XU-01 Local MCP Bridge 已启动");
  console.log(` MCP 地址: http://127.0.0.1:${PORT}/mcp`);
  console.log(` XU-01 地址: ${ROBOT_BASE_URL}`);
  console.log(" 请保持这个窗口开启");
  console.log("==============================================");
  console.log("");
});

async function shutdown() {
  await handler.close();
  httpServer.close(() => process.exit(0));
}

process.on("SIGINT", shutdown);
process.on("SIGTERM", shutdown);
