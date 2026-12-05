const processSummary = document.querySelector("#process-summary");
const currentProcess = document.querySelector("#current-process");
const eventLog = document.querySelector("#event-log");
const eventCount = document.querySelector("#event-count");
const message = document.querySelector("#message");
const processCountInput = document.querySelector("#process-count");
const loadQueueButton = document.querySelector("#load-queue");
const runNextButton = document.querySelector("#run-next");
const runAllButton = document.querySelector("#run-all");
const resetButton = document.querySelector("#reset");
const queueItems = document.querySelector("#queue-items");
const processes = new Map();
const events = [];
let readyQueue = [];
let running = false;
let activeProcess = null;

const sleep = (milliseconds) => new Promise((resolve) => setTimeout(resolve, milliseconds));

function setFlow(step) {
  const order = ["request", "fork", "exec", "threads", "mutex", "ipc", "complete"];
  const current = order.indexOf(step);
  document.querySelectorAll(".flow-step").forEach((element) => {
    const position = order.indexOf(element.dataset.step);
    element.classList.toggle("active", element.dataset.step === step);
    element.classList.toggle("complete", current >= 0 && position < current);
  });
  document.querySelector("#ipc-worker").classList.toggle("active", step === "threads");
  document.querySelector("#ipc-pipe").classList.toggle("active", step === "ipc");
  document.querySelector("#ipc-memory").classList.toggle("active", step === "ipc");
  document.querySelector("#ipc-lock").classList.toggle("active", step === "mutex" || step === "ipc");
  document.querySelector("#ipc-controller").classList.toggle("active", step === "complete");
}

function setResources(active) {
  document.querySelector("#cpu-value").textContent = active ? "3 / 4" : "4 / 4";
  document.querySelector("#memory-value").textContent = active ? "896 / 1024" : "1024 / 1024";
  document.querySelector("#io-value").textContent = active ? "1 / 2" : "2 / 2";
}

function addEvent(title, detail, processId = null) {
  const now = new Date().toLocaleTimeString([], { minute: "2-digit", second: "2-digit" });
  events.unshift({ now, title: processId ? `P${processId}: ${title}` : title, detail });
  eventLog.innerHTML = events.map((event) => `<div class="event"><time>${event.now}</time><div><strong>${event.title}</strong><small>${event.detail}</small></div></div>`).join("");
  eventCount.textContent = `${events.length} event${events.length === 1 ? "" : "s"}`;
}

function renderBoard() {
  const total = Number(processCountInput.value) || 0;
  let ready = 0;
  let completed = 0;
  processes.forEach((item) => {
    if (item.status === "READY") ready += 1;
    if (item.status === "TERMINATED") completed += 1;
  });
  processSummary.innerHTML = `
    <article class="summary-card"><span>TOTAL</span><strong>${total}</strong></article>
    <article class="summary-card"><span>READY</span><strong>${ready}</strong></article>
    <article class="summary-card"><span>RUNNING</span><strong>${running ? 1 : 0}</strong></article>
    <article class="summary-card"><span>DONE</span><strong>${completed}</strong></article>`;

  const current = activeProcess ? processes.get(activeProcess) : null;
  currentProcess.innerHTML = current
    ? `<span class="queue-label">CURRENT PROCESS</span><strong>P${activeProcess} · ${current.status}</strong><small>${current.status === "RUNNING" ? "Currently using the simulated CPU." : "Last process selected."}</small>`
    : '<span class="queue-label">CURRENT PROCESS</span><strong>None selected</strong><small>Load the ready queue to begin.</small>';

  queueItems.innerHTML = readyQueue.length
    ? readyQueue.slice(0, 18).map((id, index) => `<span class="queue-item">P${id}</span>${index < Math.min(readyQueue.length, 18) - 1 ? '<span class="queue-arrow">→</span>' : ""}`).join("") + (readyQueue.length > 18 ? `<span class="queue-empty">+${readyQueue.length - 18} waiting</span>` : "")
    : '<span class="queue-empty">Queue is empty. Load processes first.</span>';
  loadQueueButton.disabled = running || readyQueue.length > 0;
  runNextButton.disabled = running || readyQueue.length === 0;
  runAllButton.disabled = running || readyQueue.length === 0;
}

async function startProcess(id) {
  if (processes.get(id)?.status !== "READY") return;
  running = true;
  activeProcess = id;
  processes.set(id, { status: "RUNNING" });
  setResources(true); renderBoard();
  message.textContent = `Process ${id} is moving through the C core...`;
  setFlow("request");
  addEvent("GUI request", "The GUI sent a start command to the local C bridge.", id);
  const request = fetch("/api/process/start", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify({ id }) });

  await sleep(250); setFlow("fork"); addEvent("fork()", "The controller created a child process.", id);
  await sleep(300); setFlow("exec"); addEvent("exec()", "The child launched bin/worker.", id);
  await sleep(300); setFlow("threads"); addEvent("Pthreads", "The worker created two concurrent threads for its task.", id);
  await sleep(300); setFlow("mutex"); addEvent("Mutex", "Both threads updated shared progress under pthread_mutex protection.", id);
  try {
    const response = await request;
    const result = await response.json();
    if (!response.ok) throw new Error(result.error);
    addEvent("Worker finished", "The worker joined its threads and is ready to publish its completion state.", id);
    await sleep(900);
    setFlow("ipc"); addEvent("Pipe + semaphore", `Worker sent "${result.pipe_message || "completion"}" and updated shared memory under semaphore protection.`, id);
    await sleep(1200);
    setFlow("complete"); addEvent("waitpid()", "Controller collected the exit status and returned a snapshot to the GUI.", id);
    processes.set(id, { status: "TERMINATED", result });
    readyQueue = readyQueue.filter((processId) => processId !== id);
    message.textContent = `Process ${id} completed. The next process can now run.`;
  } catch (error) {
    processes.set(id, { status: "READY" });
    addEvent("Error", error.message, id);
    message.textContent = `Process ${id} failed: ${error.message}`;
  }
  running = false;
  setResources(false); renderBoard();
}

function loadQueue() {
  if (running || readyQueue.length > 0) return;
  const count = Math.max(1, Math.min(100, Number(processCountInput.value) || 1));
  processCountInput.value = count;
  readyQueue = Array.from({ length: count }, (_, index) => index + 1);
  readyQueue.forEach((id) => processes.set(id, { status: "READY" }));
  addEvent("Queue loaded", `P1 through P${count} entered the ready queue. No process is running yet.`);
  message.textContent = `Ready queue loaded with ${count} process${count === 1 ? "" : "es"}. Press Run next process.`;
  renderBoard();
}

async function runNext() {
  if (running || readyQueue.length === 0) return;
  const next = readyQueue[0];
  addEvent("Dispatcher", `The first ready process, P${next}, was selected for execution.`);
  await startProcess(next);
}

async function runAll() {
  if (running || readyQueue.length === 0) return;
  while (readyQueue.length > 0) await runNext();
  message.textContent = "Queue finished. All queued processes completed.";
}

function reset() {
  processes.clear(); events.length = 0; readyQueue = []; running = false; activeProcess = null;
  eventLog.innerHTML = '<p class="empty">Load the queue to see its events here.</p>';
  eventCount.textContent = "0 events"; message.textContent = "Ready. Choose how many processes to load.";
  setFlow(""); setResources(false); renderBoard();
}

loadQueueButton.addEventListener("click", loadQueue);
runNextButton.addEventListener("click", runNext);
runAllButton.addEventListener("click", runAll);
resetButton.addEventListener("click", reset);
setFlow(""); setResources(false); renderBoard();
