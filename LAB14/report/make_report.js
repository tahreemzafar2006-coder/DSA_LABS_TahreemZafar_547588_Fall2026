// Builds the Lab 14 report as a Word file that mirrors the lab manual's layout.
//
// Usage (from the report folder):
//   npm install          (once, installs the "docx" package)
//   node make_report.js  (writes ../CS250_Lab14_OEL_Report.docx)
// Optional arguments: <project dir> <output .docx> <logo .png>
const fs = require("fs");
const path = require("path");
const {
  Document, Packer, Paragraph, TextRun, ImageRun, Table, TableRow, TableCell, Header, Footer,
  AlignmentType, BorderStyle, WidthType, ShadingType, TabStopType, PageNumber, HeadingLevel,
  LevelFormat, VerticalAlign, PageBreak, HeightRule,
} = require("docx");

const PROJECT = process.argv[2] || path.join(__dirname, "..");
const OUT = process.argv[3] || path.join(PROJECT, "CS250_Lab14_OEL_Report.docx");
const LOGO = process.argv[4] || path.join(__dirname, "nust_logo.png");

const FONT = "Times New Roman";
const NAVY = "17365D";
const GRAY = "626262";
const BOX_FILL = "F4F5F7";
const BOX_BORDER = "BEC8D6";
const CONTENT_W = 9026; // A4 width 11906 - 2 x 1440 margins

// ---------- helpers ----------
const run = (text, o = {}) => new TextRun({ text, font: FONT, size: 22, ...o });
const toRuns = (c, o) => (Array.isArray(c) ? c : [c]).map((x) => (typeof x === "string" ? run(x, o) : x));
const fill = (text) => run(text, { highlight: "yellow" }); // things the student must fill in/confirm

function p(content, o = {}) {
  return new Paragraph({
    alignment: o.align ?? AlignmentType.JUSTIFIED,
    spacing: { before: o.before ?? 0, after: o.after ?? 120, line: o.line ?? 264 },
    indent: o.indent,
    keepNext: o.keepNext,
    children: toRuns(content, o.run),
  });
}
const bullet = (content) =>
  new Paragraph({ numbering: { reference: "bullets", level: 0 }, alignment: AlignmentType.JUSTIFIED,
    spacing: { after: 60, line: 264 }, children: toRuns(content) });

const h1 = (text) => new Paragraph({ heading: HeadingLevel.HEADING_1, children: [new TextRun({ text })] });
const h2 = (text) => new Paragraph({ heading: HeadingLevel.HEADING_2, children: [new TextRun({ text })] });
const h3 = (text) => new Paragraph({ heading: HeadingLevel.HEADING_3, children: [new TextRun({ text })] });

const noBorder = { style: BorderStyle.NONE, size: 0, color: "FFFFFF" };
const noBorders = { top: noBorder, bottom: noBorder, left: noBorder, right: noBorder };

// Shaded single-cell box like the manual's "Visual Studio C++" and "Deliverables" boxes.
function box(paragraphs) {
  const b = { style: BorderStyle.SINGLE, size: 6, color: BOX_BORDER };
  return new Table({
    width: { size: CONTENT_W, type: WidthType.DXA }, columnWidths: [CONTENT_W],
    rows: [new TableRow({ children: [new TableCell({
      width: { size: CONTENT_W, type: WidthType.DXA },
      borders: { top: b, bottom: b, right: b, left: b },
      shading: { fill: BOX_FILL, type: ShadingType.CLEAR, color: "auto" },
      margins: { top: 120, bottom: 120, left: 240, right: 240 },
      children: paragraphs,
    })] })],
  });
}

let figNo = 0;
// Empty dashed frame where a screenshot is pasted later, plus a caption.
function screenshot(what) {
  figNo++;
  const b = { style: BorderStyle.DASHED, size: 6, color: "8A96A8" };
  // Frame and caption are two rows of one table, kept together on one page.
  return [
    new Table({
      width: { size: CONTENT_W, type: WidthType.DXA }, columnWidths: [CONTENT_W],
      rows: [
        new TableRow({ cantSplit: true, height: { value: 3800, rule: HeightRule.ATLEAST }, children: [new TableCell({
          width: { size: CONTENT_W, type: WidthType.DXA }, verticalAlign: VerticalAlign.CENTER,
          borders: { top: b, bottom: b, left: b, right: b },
          children: [p([run(`[ Paste screenshot here: ${what} ]`, { italics: true, color: "8A96A8" })],
            { align: AlignmentType.CENTER, after: 0, keepNext: true })],
        })] }),
        new TableRow({ cantSplit: true, children: [new TableCell({
          width: { size: CONTENT_W, type: WidthType.DXA }, borders: noBorders,
          children: [p([run(`Figure ${figNo}: `, { bold: true, size: 20 }), run(what, { size: 20 })],
            { align: AlignmentType.CENTER, before: 80, after: 0 })],
        })] }),
      ],
    }),
    p("", { after: 120 }),
  ];
}

let tabNo = 0;
// Data table in the style of the manual's rubric table: rules top/bottom, bold header.
function dataTable(headers, rows, widths, caption, o = {}) {
  tabNo++;
  const sz = o.size ?? 18;
  const rule = { style: BorderStyle.SINGLE, size: 8, color: "000000" };
  const thin = { style: BorderStyle.SINGLE, size: 4, color: "BFBFBF" };
  const align = o.align ?? headers.map((_, i) => (i === 0 ? AlignmentType.LEFT : AlignmentType.RIGHT));
  const cell = (text, i, isHead, isLast) => new TableCell({
    width: { size: widths[i], type: WidthType.DXA },
    borders: { left: noBorder, right: noBorder, top: isHead ? rule : thin, bottom: isHead || isLast ? rule : thin },
    shading: isHead ? { fill: BOX_FILL, type: ShadingType.CLEAR, color: "auto" } : undefined,
    margins: { top: 40, bottom: 40, left: 80, right: 80 },
    children: [new Paragraph({ alignment: isHead ? AlignmentType.LEFT : align[i], spacing: { after: 0 },
      children: toRuns(text, { size: sz, bold: isHead })})],
  });
  return [
    p([run(`Table ${tabNo}: `, { bold: true, size: 20 }), run(caption, { size: 20 })],
      { align: AlignmentType.LEFT, before: 120, after: 60, keepNext: true }),
    new Table({
      width: { size: widths.reduce((a, b) => a + b, 0), type: WidthType.DXA }, columnWidths: widths,
      rows: [
        new TableRow({ tableHeader: true, children: headers.map((h, i) => cell(h, i, true, false)) }),
        ...rows.map((r, ri) => new TableRow({ children: r.map((c, i) => cell(c, i, false, ri === rows.length - 1)) })),
      ],
    }),
    p("", { after: 120 }),
  ];
}

const navyRule = (size, o = {}) => new Paragraph({
  spacing: { before: o.before ?? 0, after: o.after ?? 0 }, indent: o.indent,
  border: { bottom: { style: BorderStyle.SINGLE, size, color: NAVY, space: 1 } }, children: [],
});

// ---------- cover page (mirrors page 1 of the PDF) ----------
const coverInfo = [
  ["Date", "25-December-2026"],
  ["Time", "09:00 AM–12:00 PM & 2:30 PM–5:00 PM"],
  ["Instructor(s)", "Dr. Faisal Shafait"],
  ["Lab Engineer", "Hamza Fayyaz"],
  ["Mapped CLO", null],
  ["Student Name", ""],
  ["Registration No.", ""],
];
const CLOS = [
  "CLO2 : Solve a given real time problem by applying appropriate data structure and algorithm.",
  "CLO4 : Demonstrate commitment to professional ethics by following engineering norms applicable to the software industry.",
];
const coverTable = new Table({
  width: { size: 7900, type: WidthType.DXA }, columnWidths: [2000, 5900],
  alignment: AlignmentType.CENTER,
  rows: coverInfo.map(([k, v]) => new TableRow({ children: [
    new TableCell({ width: { size: 2000, type: WidthType.DXA }, borders: noBorders,
      children: [p(run(k, { bold: true }), { align: AlignmentType.LEFT, after: 80 })] }),
    new TableCell({ width: { size: 5900, type: WidthType.DXA }, borders: noBorders,
      children: v === null
        ? CLOS.map((c) => p(run(c, { bold: true }), { align: AlignmentType.LEFT, after: 0 }))
        : v === ""
          ? [new Paragraph({ spacing: { after: 80 }, border: { bottom: { style: BorderStyle.DOTTED, size: 6, color: GRAY, space: 1 } },
              children: [run(" ")] })]
          : [p(v, { align: AlignmentType.LEFT, after: 80 })] }),
  ] })),
});

const cover = [
  new Paragraph({ alignment: AlignmentType.CENTER, spacing: { after: 360 }, children: [
    new ImageRun({ type: "png", data: fs.readFileSync(LOGO), transformation: { width: 440, height: 58 },
      altText: { title: "NUST SEECS", description: "NUST SEECS logo", name: "logo" } }),
  ] }),
  navyRule(18, { after: 200 }),
  navyRule(8, { after: 900 }),
  p(run("Faculty of Computing", { bold: true, size: 29, color: NAVY }), { align: AlignmentType.CENTER, after: 40 }),
  p(run("Department of Computing", { size: 24 }), { align: AlignmentType.CENTER, after: 240 }),
  p(run("Laboratory Manual", { size: 24 }), { align: AlignmentType.CENTER, after: 1000 }),
  p(run("CS-250 : Data Structure and Algorithms", { bold: true, size: 24 }), { align: AlignmentType.CENTER, after: 40 }),
  p("Class: BESE 16AB    •    Semester: Fall 2026", { align: AlignmentType.CENTER, after: 480 }),
  navyRule(8, { indent: { left: 780, right: 780 }, after: 300 }),
  p(run("Experiment No. 14", { size: 24 }), { align: AlignmentType.CENTER, after: 120 }),
  p(run("Open Ended Lab", { bold: true, size: 34, color: NAVY }), { align: AlignmentType.CENTER, after: 60 }),
  p(run("Solution Report", { size: 24, italics: true, color: GRAY }), { align: AlignmentType.CENTER, after: 200 }),
  navyRule(8, { indent: { left: 780, right: 780 }, after: 700 }),
  coverTable,
];

const coverFooter = new Footer({ children: [
  new Paragraph({ alignment: AlignmentType.CENTER, spacing: { after: 60 },
    border: { top: { style: BorderStyle.SINGLE, size: 4, color: "D0D0D0", space: 6 } },
    children: [run("National University of Sciences and Technology (NUST) • School of Electrical Engineering and Computer Science", { size: 18, color: GRAY })] }),
  new Paragraph({ tabStops: [{ type: TabStopType.RIGHT, position: CONTENT_W }],
    border: { top: { style: BorderStyle.SINGLE, size: 8, color: "000000", space: 4 } },
    children: [run("Department of Computing, SEECS — NUST", { size: 18, color: GRAY }), run("\tLaboratory Manual", { size: 18, color: GRAY })] }),
] });

const mainHeader = new Header({ children: [
  new Paragraph({ tabStops: [{ type: TabStopType.RIGHT, position: CONTENT_W }],
    border: { bottom: { style: BorderStyle.SINGLE, size: 8, color: "000000", space: 4 } },
    children: [run("CS-250 — Lab 14", { bold: true, size: 18, color: NAVY }), run("\tBESE 16AB", { size: 18, color: GRAY })] }),
] });
const mainFooter = new Footer({ children: [
  new Paragraph({ tabStops: [{ type: TabStopType.RIGHT, position: CONTENT_W }],
    border: { top: { style: BorderStyle.SINGLE, size: 8, color: "000000", space: 4 } },
    children: [
      run("Department of Computing, SEECS — NUST", { size: 18, color: GRAY }),
      run("\tPage ", { size: 18, color: GRAY }),
      new TextRun({ children: [PageNumber.CURRENT], font: FONT, size: 22 }),
      run(" of ", { size: 18, color: GRAY }),
      new TextRun({ children: [PageNumber.TOTAL_PAGES_IN_SECTION], font: FONT, size: 18, color: GRAY }),
    ] }),
] });

// ---------- sections 1-8 (verbatim from the PDF) ----------
const manual = [
  h1("1   Introduction"),
  p("Suppose NUST plans to extend its campus fibre network. Existing ducts take longer routes but avoid excavation. A shorter route may require digging across a road. Which links should NUST build, and which software should it use to evaluate future proposals?"),
  h1("2   Objectives"),
  p("Model a network planning problem, investigate a design choice and defend a recommendation using two C++ implementations of Prim’s minimum spanning tree (MST) algorithm."),
  h1("3   Tools/Software Requirement"),
  box([p("Visual Studio C++", { after: 0 })]),
  h1("4   Helping Material"),
  p("Lecture slides and textbook sections on graph representations, binary heaps and Prim’s algorithm."),
  h1("5   Description"),
  p("Choose a group of buildings and propose a connected network of possible routes with genuine alternatives. Decide which routes are feasible and what each would cost. Explain what your edge weights include, what they leave out and why an MST is appropriate. You may use a sketch and plausible estimates. No campus survey is required."),
  h1("6   Lab Tasks"),
  p([run("Design question. ", { bold: true }), "What uncertainty could change your preferred network? Formulate a question you can test. Before running the code, record your prediction and what evidence would make you reconsider it."]),
  p([run("Software design. ", { bold: true }), "Implement Prim’s algorithm twice, once without a heap and once with a binary min-heap. Choose and justify how each version stores the graph and selects the next vertex. Devise a way to check that each solution spans the network at minimum cost."]),
  p([run("Investigation. ", { bold: true }), "Test your prediction and compare both implementations fairly. Decide what to vary, what to hold constant and how to measure performance. Choose test cases that could expose a weakness in your preferred implementation. Explain your observations using the time complexity of each version."]),
  p([run("Recommendation. ", { bold: true }), "Defend a set of links and a choice of software for NUST. How sensitive is each decision to your assumptions? Explain what your evidence leaves unresolved."]),
  h1("7   Deliverables"),
  box([p("Submit a proposal that another student could reproduce. Include your initial question, model, code, test design, results and reasoning. Choose how best to present the evidence.", { after: 0, align: AlignmentType.LEFT })]),
  h1("8   Important Note"),
  p("Distinguish estimates from measurements. Credit sources and reused code. Keep your original results, including any that challenge your recommendation. Document your C++ classes and design decisions."),
];

// ---------- section 9: the solution ----------
const R = AlignmentType.RIGHT, L = AlignmentType.LEFT, C = AlignmentType.CENTER;

const candidates = [
  ["DataCentre – SEECS", "150", "90", "0", "222,500", "210,500", "Trench"],
  ["DataCentre – Library", "600", "280", "1", "650,000", "786,000", "Duct"],
  ["SEECS – NBS", "820", "330", "1", "859,000", "858,500", "Trench"],
  ["SEECS – SMME", "–", "420", "1", "–", "989,000", "Trench"],
  ["SEECS – Library", "340", "–", "0", "403,000", "–", "Duct"],
  ["SEECS – SCME", "–", "500", "2", "–", "1,405,000", "Trench"],
  ["Library – Admin", "260", "210", "0", "327,000", "384,500", "Duct"],
  ["Library – NBS", "450", "–", "0", "507,500", "–", "Duct"],
  ["Library – SADA", "760", "340", "1", "802,000", "873,000", "Duct"],
  ["Admin – NBS", "400", "240", "1", "460,000", "728,000", "Duct"],
  ["Admin – SCME", "680", "310", "1", "726,000", "829,500", "Duct"],
  ["Admin – Medical", "380", "220", "1", "441,000", "699,000", "Duct"],
  ["SMME – SCME", "320", "230", "0", "384,000", "413,500", "Duct"],
  ["SMME – NICE", "–", "380", "1", "–", "931,000", "Trench"],
  ["SCME – NICE", "620", "270", "1", "669,000", "771,500", "Duct"],
  ["SCME – Hostels", "1,100", "430", "1", "1,125,000", "1,003,500", "Trench"],
  ["NBS – SADA", "520", "–", "0", "574,000", "–", "Duct"],
  ["SADA – Hostels", "560", "290", "1", "612,000", "800,500", "Duct"],
  ["NICE – Hostels", "–", "480", "2", "–", "1,376,000", "Trench"],
  ["Medical – Hostels", "450", "–", "0", "507,500", "–", "Duct"],
];

const mstLinks = [
  ["DataCentre – SEECS", "Trench (90 m)", "210,500"],
  ["SEECS – Library", "Duct (340 m)", "403,000"],
  ["Library – Admin", "Duct (260 m)", "327,000"],
  ["Admin – NBS", "Duct (400 m)", "460,000"],
  ["Admin – Medical", "Duct (380 m)", "441,000"],
  ["Admin – SCME", "Duct (680 m)", "726,000"],
  ["SMME – SCME", "Duct (320 m)", "384,000"],
  ["SCME – NICE", "Duct (620 m)", "669,000"],
  ["NBS – SADA", "Duct (520 m)", "574,000"],
  ["Medical – Hostels", "Duct (450 m)", "507,500"],
  [run("Total (10 links)", { bold: true, size: 18 }), "", run("4,702,000", { bold: true, size: 18 })],
];

const bench = [
  ["Sparse (deg 8)", "500", "2,000", "0.968", "0.079", "12.29", "1,144"],
  ["Sparse (deg 8)", "1,000", "4,000", "3.938", "0.164", "24.07", "2,283"],
  ["Sparse (deg 8)", "2,000", "8,000", "16.700", "0.346", "48.25", "4,598"],
  ["Sparse (deg 8)", "3,000", "12,000", "37.245", "0.620", "60.04", "6,957"],
  ["Sparse (deg 8)", "5,000", "20,000", "110.910", "1.076", "103.10", "11,410"],
  ["Medium (10%)", "500", "12,475", "0.974", "0.182", "5.35", "2,065"],
  ["Medium (10%)", "1,000", "49,950", "3.932", "0.580", "6.78", "4,832"],
  ["Medium (10%)", "2,000", "199,900", "16.649", "2.080", "8.00", "11,079"],
  ["Medium (10%)", "4,000", "799,800", "70.829", "8.755", "8.09", "24,648"],
  ["Complete", "250", "31,125", "0.234", "0.177", "1.32", "1,473"],
  ["Complete", "500", "124,750", "0.991", "0.543", "1.82", "3,187"],
  ["Complete", "1,000", "499,500", "4.053", "1.811", "2.24", "7,028"],
  ["Complete", "2,000", "1,999,000", "18.602", "6.992", "2.66", "15,700"],
  ["Complete", "3,000", "4,498,500", "41.106", "16.092", "2.55", "24,586"],
  ["Complete (adversarial)", "250", "31,125", "0.081", "0.136", "0.60", "31,125"],
  ["Complete (adversarial)", "500", "124,750", "0.360", "0.770", "0.47", "124,750"],
  ["Complete (adversarial)", "1,000", "499,500", "1.215", "2.128", "0.57", "499,500"],
  ["Complete (adversarial)", "2,000", "1,999,000", "5.848", "8.988", "0.65", "1,999,000"],
  ["Complete (adversarial)", "3,000", "4,498,500", "11.283", "21.007", "0.54", "4,498,500"],
];

const solution = [
  h1("9   Solution"),

  // ---- 9.1 ----
  h2("Initial question, prediction and decision criteria"),
  p([run("Uncertainty. ", { bold: true }), "The least reliable number in the model is the cost of excavation (trenching, new duct, reinstatement and road crossings). It depends on soil, buried services, permits and road-reinstatement rules, none of which were surveyed. The second uncertainty is the condition of the existing ducts: an old duct may need cleaning or partial repair before fibre can be pulled through it."]),
  p([run("Testable questions. ", { bold: true })], { after: 60 }),
  bullet([run("Network: ", { bold: true }), "over what range of excavation cost (as a multiple of the estimate) does the minimum-cost network stay the same, and which links change first outside that range?"]),
  bullet([run("Software: ", { bold: true }), "for which graph sizes and densities is Prim with a binary min-heap faster than Prim without a heap, and can a dense input make the heap version slower?"]),
  p([run("Prediction (recorded before running the code). ", { bold: true }),
     fill("[Confirm or replace with the prediction you wrote before running the code.]")], { before: 120 }),
  bullet("Most chosen links will use existing ducts, because each road crossing adds an estimated PKR 300,000. The chosen network will stay the same while excavation cost is within ±25% of the estimate. The first change will be on a short link with no road crossing, where duct and trench costs are close."),
  bullet("The heap version will be much faster on sparse graphs (E ≈ 4V), and the gap will grow with V. The no-heap version will be faster on complete graphs, because Θ(V²) is less than O(V² log V)."),
  p([run("Evidence that would make me reconsider. ", { bold: true }), "If the network changes for an excavation multiplier between 0.9 and 1.1, the recommendation is fragile and needs a site survey before building. If the heap version is faster on complete graphs, my dense-graph prediction is wrong and I must explain why using operation counts, not only the worst-case bound."], { before: 120 }),
  p([run("Decision criteria. ", { bold: true }), "Network: (1) connect every building, (2) minimum estimated capital cost, (3) prefer a network that stays optimal over the widest range of assumptions. Software: (1) both versions must pass every correctness check, (2) speed on the graph sizes NUST is likely to evaluate (tens to a few thousand nodes, each with a few feasible routes), (3) memory use."]),

  // ---- 9.2 ----
  h2("Network model and assumptions"),
  p([run("Buildings (11 vertices). ", { bold: true }), "Data Centre (root, holds the core switch), SEECS, NBS, SMME, SCME, Central Library, Admin Block, SADA, NICE, Hostels and Medical Centre."]),
  p([run("Candidate routes (20 pairs). ", { bold: true }), "16 pairs have an existing duct and 16 have a feasible trench route, so 12 pairs offer a genuine choice between a longer duct and a shorter dug route. Four pairs are duct-only (a trench would cross a building or protected area) and four are trench-only (no duct exists). Laying fibre twice on one pair makes no sense, so each pair becomes one graph edge whose weight is the cheaper of its options. Lengths are rough walking-distance guesses from a campus sketch."]),
  p([run("Edge weight (one-off capital cost, PKR): ", { bold: true })], { after: 40 }),
  bullet([run("Duct:  ", { bold: true }), "L_duct × (cable + duct pulling) + termination"]),
  bullet([run("Trench:  ", { bold: true }), "L_trench × (cable + trenching) + crossings × road crossing + termination"]),
  ...dataTable(["Parameter", "Value (PKR)", "Status"],
    [["Cable, armoured single-mode, supplied and laid", "350 / m", "Estimate"],
     ["Duct pulling (rodding, cleaning, pulling)", "600 / m", "Estimate"],
     ["Trenching (excavation, HDPE duct, backfill, reinstatement)", "1,100 / m", "Estimate"],
     ["Road crossing (cutting, reinstatement, traffic control)", "300,000 each", "Estimate"],
     ["Termination (splicing and patch panels, both ends)", "80,000 per link", "Estimate"]],
    [5000, 2000, 2026], "Unit costs. These are assumed planning figures, not quotations or measurements.",
    { align: [L, R, L] }),
  p([run("What the weights include: ", { bold: true }), "cable, labour, excavation and reinstatement, road crossings, splicing. ",
     run("What they leave out: ", { bold: true }), "maintenance, outage risk, traffic disruption during digging, future capacity, approval time and redundancy. The termination cost is the same on every link and every spanning tree has exactly V − 1 links, so it adds the same amount to every tree and cannot change which tree is cheapest."]),
  p([run("Why an MST. ", { bold: true }), "The goal is to connect every building at the lowest one-off cost. All costs are positive, so any cheapest connected set of links contains no cycle (removing a link from a cycle keeps the network connected and lowers the cost). The cheapest connected network is therefore a minimum spanning tree. Its known weakness is that it has no backup path; this is discussed in the limitations."]),
  ...dataTable(["Link", "Duct m", "Trench m", "Roads", "Duct PKR", "Trench PKR", "Cheaper"], candidates,
    [2226, 900, 1000, 800, 1400, 1500, 1200], "Candidate links and their estimated costs (program output, baseline assumptions).",
    { align: [L, R, R, R, R, R, L] }),
  ...screenshot("network sketch rendered from campus_mst.dot (chosen links in blue, other candidates dashed)"),

  // ---- 9.3 ----
  h2("C++ code and correctness evidence"),
  p("The full source code is listed in Appendix A and can be built in Visual Studio (Empty C++ project, Release | x64). The program has no external dependencies."),
  ...dataTable(["File", "Classes / functions", "Responsibility"],
    [["Graph.h", "Edge, MSTResult, OpCounter, AdjMatrixGraph, AdjListGraph", "Shared types and both graph representations built from one edge list"],
     ["MinHeap.h", "IndexedMinHeap", "Binary min-heap with position index: push, popMin, decreaseKey in O(log V)"],
     ["PrimArray.h", "primArray()", "Version A: Prim without a heap"],
     ["PrimHeap.h", "primHeap()", "Version B: Prim with the binary min-heap"],
     ["Verify.h", "DisjointSet, verifyMST(), kruskalCost(), bruteForceMSTCost()", "Independent correctness checks"],
     ["CampusModel.h", "CostParams, CandidateLink, CampusModel", "Buildings, routes and the cost model (all estimates)"],
     ["Experiments.h", "runCampus(), runCorrectnessTests(), runSensitivity(), runBenchmark()", "Experiment drivers, CSV output"]],
    [1500, 3500, 4026], "Program structure.", { align: [L, L, L] }),
  h3("Version A: Prim without a heap"),
  p([run("Storage: ", { bold: true }), "adjacency matrix (V × V contiguous array, INF where there is no edge). ",
     run("Next vertex: ", { bold: true }), "a linear scan of key[] over all vertices not yet in the tree. ",
     run("Why: ", { bold: true }), "the scan already costs O(V) for each added vertex, so relaxing a full matrix row (also O(V)) adds no asymptotic cost and reads memory in order, which suits the CPU cache. Time is Θ(V²) whatever the number of edges; memory is O(V²)."]),
  h3("Version B: Prim with a binary min-heap"),
  p([run("Storage: ", { bold: true }), "adjacency list. ",
     run("Next vertex: ", { bold: true }), "popMin() on an indexed binary min-heap that holds only frontier vertices. When a cheaper edge to a frontier vertex is found, decreaseKey moves it up the heap, so each vertex is in the heap at most once. ",
     run("Why: ", { bold: true }), "each vertex's relaxation touches only its real neighbours, giving O((V + E) log V) time and O(V + E) memory. The position index makes decreaseKey O(log V) without searching the heap."]),
  h3("How correctness is checked"),
  bullet([run("Spanning check: ", { bold: true }), "exactly V − 1 edges, every edge exists in the input, no cycle (union-find) and all vertices in one component."]),
  bullet([run("Optimality certificate (cycle property): ", { bold: true }), "a spanning tree is minimum if and only if every graph edge (u, v, w) satisfies w ≥ the heaviest tree edge on the tree path from u to v. This proves minimality without trusting another MST algorithm."]),
  bullet([run("Cross-check: ", { bold: true }), "total cost must equal Kruskal’s algorithm, which works differently (sort edges, union-find)."]),
  bullet([run("Brute force: ", { bold: true }), "for small graphs, every subset of V − 1 edges is tried. For the campus graph that is C(20,10) = 184,756 subsets."]),
  ...dataTable(["Test group", "Graphs", "Checked against"],
    [["Campus model, baseline costs", "1", "Certificate, Kruskal, brute force"],
     ["Edge cases: single vertex, two vertices, parallel edges, all-equal weights, disconnected graph", "5", "Expected answer, brute force"],
     ["Tiny random graphs, V = 2–7, weights 1–4 (many ties)", "500", "Certificate, Kruskal, brute force"],
     ["Medium random graphs, V = 50/120/300, density 2%/20%/100%", "27", "Certificate, Kruskal"],
     ["Adversarial complete graph, V = 200", "1", "Certificate, Kruskal"],
     ["Root independence: same cost from all 60 start vertices", "1", "Both versions"]],
    [5226, 900, 2900], "Correctness test suite. Result: 2,104 checks passed, 0 failed (measured).",
    { align: [L, R, L] }),
  p("On the campus graph both versions returned the same ten links with a total of PKR 4,702,000, and both passed every check (Table 5)."),
  ...dataTable(["Recommended link", "Option", "Estimated cost (PKR)"], mstLinks, [3800, 2600, 2626],
    "Minimum spanning tree for the campus (identical from Version A and Version B).", { align: [L, L, R] }),
  ...screenshot("program output of the campus model showing both versions and “verification: OK”"),
  ...screenshot("program output of the correctness tests (Passed: 2104, Failed: 0)"),

  // ---- 9.4 ----
  h2("Experimental design and results"),
  h3("Part 1: Sensitivity of the network (tests the design question)"),
  p([run("Varied: ", { bold: true }), "the excavation multiplier digMult from 0.05 to 4.00 in steps of 0.05 (scales trenching and road crossings), then separately the duct multiplier ductMult from 0.25 to 2.00 in steps of 0.025 (scales duct pulling). ",
     run("Held constant: ", { bold: true }), "every other cost, the buildings and the candidate routes. The program prints a row only when the chosen set of links changes. Each run is solved by both versions, which must agree."]),
  ...dataTable(["digMult", "MST cost (PKR)", "Change in chosen links"],
    [["0.25", "2,875,000", "(first value; many trench links)"],
     ["0.40", "3,581,000", "+ SEECS–Library duct, − DataCentre–Library trench"],
     ["0.50", "3,974,500", "+ Medical–Hostels duct, − Library–SADA trench"],
     ["0.55", "4,123,500", "Admin–Medical and Admin–NBS switch trench → duct"],
     ["0.65", "4,357,650", "+ NBS–SADA duct, − SADA–Hostels trench"],
     ["0.80", "4,619,500", "Library–Admin switches trench → duct"],
     ["0.85", "4,678,700", "Admin–SCME and SCME–NICE switch trench → duct"],
     ["0.90", "4,692,100", "SMME–SCME switches trench → duct"],
     [run("1.00", { bold: true, size: 18 }), run("4,702,000", { bold: true, size: 18 }), run("baseline: no change from 0.90", { bold: true, size: 18 })],
     ["1.15", "4,714,000", "DataCentre–SEECS switches trench → duct (no further change up to 4.00)"]],
    [1100, 1800, 6126], "Effect of excavation cost on the chosen network (program output).", { align: [R, R, L] }),
  ...dataTable(["ductMult", "MST cost (PKR)", "Change in chosen links"],
    [["0.250", "2,860,000", "(first value)"],
     ["0.875", "4,404,250", "DataCentre–SEECS switches duct → trench"],
     [run("1.000", { bold: true, size: 18 }), run("4,702,000", { bold: true, size: 18 }), run("baseline: no change from 0.875", { bold: true, size: 18 })],
     ["1.175", "5,114,750", "SMME–SCME switches duct → trench"],
     ["1.275", "5,325,050", "Admin–SCME switches duct → trench"],
     ["1.300", "5,360,500", "SCME–NICE switches duct → trench"],
     ["1.375", "5,465,250", "Library–Admin switches duct → trench"],
     ["1.750", "5,928,000", "+ SADA–Hostels trench, − NBS–SADA duct"]],
    [1100, 1800, 6126], "Effect of duct condition on the chosen network (program output).", { align: [R, R, L] }),
  ...dataTable(["Unavailable option", "New cost (PKR)", "Increase", "Replacement"],
    [["DataCentre–SEECS trench", "4,714,000", "0.3%", "same pair by duct"],
     ["SMME–SCME duct", "4,731,500", "0.6%", "same pair by trench"],
     ["NBS–SADA duct", "4,740,000", "0.8%", "SADA–Hostels duct"],
     ["Admin–NBS duct", "4,749,500", "1.0%", "NBS–Library duct"],
     ["Library–Admin duct", "4,759,500", "1.2%", "same pair by trench"],
     ["SCME–NICE duct", "4,804,500", "2.2%", "same pair by trench"],
     ["Admin–SCME duct", "4,805,500", "2.2%", "same pair by trench"],
     ["Medical–Hostels duct", "4,806,500", "2.2%", "SADA–Hostels duct"],
     ["Admin–Medical duct", "4,873,000", "3.6%", "SADA–Hostels duct"],
     ["SEECS–Library duct", "4,949,000", "5.3%", "DataCentre–Library duct"]],
    [2700, 1700, 1100, 3526], "What happens if one chosen option turns out to be impossible (e.g. a collapsed duct or a refused dig permit).",
    { align: [L, R, R, L] }),
  ...screenshot("program output of the sensitivity analysis, parts (a), (b) and (c)"),

  h3("Part 2: Fair comparison of the two implementations"),
  bullet([run("Varied: ", { bold: true }), "number of vertices V and density: sparse (average degree 8, E = 4V), medium (10% of all pairs), complete, and an adversarial complete graph."]),
  bullet([run("Held constant: ", { bold: true }), "both versions get the same edge list (seed 12345 + V); start vertex 0; random weights uniform in 1–1,000,000; same compiler, flags and machine."]),
  bullet([run("Measured: ", { bold: true }), "wall-clock time of the MST computation only (std::chrono::steady_clock); building the graph is not timed. One untimed warm-up run, then 7 timed runs per case with the order alternating A,B / B,A; the median is reported. Machine-independent operation counts (comparisons, successful key updates) are reported too. Every run is saved in benchmark_raw.csv."]),
  bullet([run("Test aimed at the preferred version’s weakness: ", { bold: true }), "on the adversarial graph w(i, j) = (V − i)·V + j, Prim adds vertices in order 0, 1, 2, … and every relaxation succeeds, so the heap version performs E decreaseKey operations instead of the few that random weights cause."]),
  p([run("Test conditions: ", { bold: true }), "Intel Core i7-13620H, 16 GB RAM, Windows 11, g++ 16.2.0 (MSYS2) with -O2. ",
     fill("[Replace with your machine and your Visual Studio Release | x64 results if you re-run the benchmark.]")], { before: 120 }),
  ...dataTable(["Graph", "V", "E", "A ms", "B ms", "A / B", "B key updates"], bench,
    [2026, 900, 1400, 1100, 1100, 1000, 1500],
    "Benchmark results, median of 7 runs (measured). A/B > 1 means the heap version was faster.",
    { size: 17, align: [L, R, R, R, R, R, R] }),
  ...screenshot("program output of the benchmark"),
  h3("Explaining the results with time complexity"),
  bullet([run("Version A is Θ(V²) regardless of E. ", { bold: true }), "Its comparison count is the same for every density at a given V (375,250 for V = 500; 1,500,500 for V = 1,000), and its time roughly quadruples each time V doubles (0.97 → 3.94 → 16.7 ms on sparse graphs)."]),
  bullet([run("Version B on sparse graphs is O(E log V) with E = 4V. ", { bold: true }), "Ten times more vertices cost about 14 times more time (0.079 → 1.076 ms), so the advantage of B grows with size, from 12× at V = 500 to 103× at V = 5,000. This matches the prediction."]),
  bullet([run("Version B on random complete graphs was faster than A (1.3–2.7×). ", { bold: true }), "This contradicts my prediction. O(E log V) is a worst-case bound: the log V cost is paid only when a relaxation succeeds. With random weights only about V·ln V relaxations succeed (7,028 for V = 1,000, compared with 1,000 × ln 1,000 ≈ 6,908), so B mostly does about V²/2 cheap comparisons, while A does about 1.5·V²."]),
  bullet([run("On the adversarial complete graph, Version A won (B took 1.5–2.1× as long). ", { bold: true }), "Here every one of the E relaxations succeeds (key updates = E), so B pays heap overhead on all V²/2 edges. In this input each decreaseKey needs only one comparison, so it is still not the full log V worst case; a harder input would widen the gap."]),
  bullet([run("An observation I cannot explain from complexity alone: ", { bold: true }), "Version A ran faster on the adversarial graph than on the random complete graph of the same size (11.3 ms versus 41.1 ms at V = 3,000), even though it does exactly the same number of comparisons. A likely cause is branch prediction on the regular weight pattern, but I did not test this."]),

  // ---- 9.5 ----
  h2("Recommendation and limitations"),
  p([run("Links. ", { bold: true }), "Build the ten links in Table 5: nine through existing ducts and one new 90 m trench (DataCentre–SEECS), estimated at PKR 4.70 million. This network is unchanged for excavation costs from 0.90× to 1.10× the estimate and for duct costs from 0.875× to 1.15×, which meets my ±10% robustness criterion but not the ±25% I predicted."]),
  p([run("How sensitive is it? ", { bold: true }), "The DataCentre–SEECS choice is effectively a tie: the duct option costs only PKR 12,000 (0.3%) more. I would decide it on non-cost grounds and prefer the duct, because it avoids digging next to the data centre. If excavation turns out to be cheaper than 0.9× the estimate, trench links progressively replace ducts; if old ducts need more than 1.175× the assumed pulling cost, trenches start to win. The most valuable single survey is the SEECS–Library duct: losing it raises the cost by 5.3%, the most of any link."]),
  p([run("Software. ", { bold: true }), "Use Version B (binary min-heap with adjacency list) to evaluate future proposals. Real campus route networks are sparse, because each building has only a few feasible routes; there B is up to 100× faster and needs O(V + E) memory instead of O(V²). This decision is qualified: if a future study treats every pair of nodes as a candidate (a complete graph) with structured costs, Version A can be about twice as fast. For the current 11-building problem both versions finish in microseconds, so the software choice matters only for larger future studies."]),
  p([run("What the evidence leaves unresolved.", { bold: true })], { after: 60 }),
  bullet("Every length and unit cost is an estimate; no survey or quotation was used. The ranking of close links (DataCentre–SEECS, SEECS–NBS) could reverse with real figures."),
  bullet("An MST has no redundancy: one cut cable disconnects every building beyond it. A ring or two-connected design may be worth its extra cost, and the MST cannot answer that question."),
  bullet("The model does not allow new junction points between buildings (a Steiner tree could be cheaper), and it ignores capacity, maintenance and disruption."),
  bullet("The multipliers were varied one at a time, not together, so combined changes were not tested."),
  bullet("Timings come from one machine and one compiler; the adversarial case is not the absolute worst case for the heap; campus-sized runs are too fast to time reliably and were not measured."),
  p([run("Sources and credit. ", { bold: true }), "Prim’s algorithm, binary heaps and the cycle property follow the CS-250 lecture slides and T. H. Cormen et al., ", run("Introduction to Algorithms", { italics: true }), ", 3rd ed., MIT Press, Chapters 6 and 23. No third-party code was used. ",
     fill("[State any AI or other assistance you used, as required by the course policy.]")], { before: 120 }),
];

// ---------- sections 10, 11 (verbatim) ----------
const RUB = { size: 16 };
function rubricTable() {
  const widths = [1450, 2050, 2150, 2526, 850];
  const rule = { style: BorderStyle.SINGLE, size: 8, color: "000000" };
  const thin = { style: BorderStyle.SINGLE, size: 4, color: "000000" };
  const cell = (t, i, top, bottom, bold) => new TableCell({
    width: { size: widths[i], type: WidthType.DXA },
    borders: { left: noBorder, right: noBorder, top: top || noBorder, bottom: bottom || noBorder },
    margins: { top: 40, bottom: 40, left: 60, right: 60 },
    children: [new Paragraph({ alignment: i === 0 || i === 4 ? AlignmentType.LEFT : AlignmentType.JUSTIFIED,
      spacing: { after: 0 }, children: [run(t, { ...RUB, bold })] })],
  });
  const head = (cols, top) => new TableRow({ children: cols.map((c, i) => cell(c, i, top, thin, true)) });
  const body = (cols, bottom) => new TableRow({ children: cols.map((c, i) => cell(c, i, null, bottom, i === 0)) });
  return new Table({
    width: { size: CONTENT_W, type: WidthType.DXA }, columnWidths: widths,
    rows: [
      head(["Assessment", "Doesn’t meet Expectation (1–3)", "Meets Expectation (4–6)", "Exceeds Expectation (7)", "Marks"], rule),
      body(["Software Problem Realization (CLO2)",
        "The model lacks feasible alternatives or a clear objective. The student cannot verify both programs or support a recommendation with evidence.",
        "The student explains the model, verifies both versions and compares them. The tests give limited insight into when the recommended design or software might change.",
        "The student frames a testable question, justifies the model, verifies both versions and uses fair tests and complexity analysis to defend or qualify both decisions.", ""], thin),
      head(["Assessment", "Doesn’t meet Expectation (1)", "Meets Expectation (2)", "Exceeds Expectation (3)", "Marks"], null),
      body(["Ethical Conduct & Professional Responsibility (CLO4)",
        "The student presents estimates as observations, omits credit for borrowed work or cannot account for reported results.",
        "The student credits sources and distinguishes estimates from measurements. Missing test details make some results difficult to reproduce.",
        "The student documents sources, assumptions and test conditions, preserves original results and reports conflicting evidence and limitations honestly.", ""], rule),
    ],
  });
}

const closing = [
  h1("10   Deliverables"),
  box([p("Complete Section 9 and submit this Word file on the LMS. Demonstrate both versions and defend one design decision. Be prepared to explain how a change in an assumption could affect your recommendation.", { after: 0, align: AlignmentType.LEFT })]),
  h1("11   Lab Rubrics"),
  rubricTable(),
];

// ---------- Appendix A: source code ----------
const codeFiles = ["main.cpp", "Graph.h", "MinHeap.h", "PrimArray.h", "PrimHeap.h", "Verify.h", "CampusModel.h", "Experiments.h"];
const appendix = [
  new Paragraph({ children: [new PageBreak()] }),
  h1("Appendix A   Source Code"),
  p("Build: Visual Studio → Empty C++ project → add the files below → Release | x64 → Ctrl+F5. Optional command arguments: campus, test, sens, bench, quick. Command line alternative: cl /O2 /EHsc /std:c++14 main.cpp /Fe:Lab14.exe"),
];
for (const f of codeFiles) {
  appendix.push(h3(f));
  const lines = fs.readFileSync(path.join(PROJECT, f), "utf8").replace(/\r/g, "").replace(/\n+$/, "").split("\n");
  const codeB = { style: BorderStyle.SINGLE, size: 4, color: BOX_BORDER };
  appendix.push(new Table({
    width: { size: CONTENT_W, type: WidthType.DXA }, columnWidths: [CONTENT_W],
    rows: [new TableRow({ cantSplit: false, children: [new TableCell({
      width: { size: CONTENT_W, type: WidthType.DXA },
      borders: { top: codeB, bottom: codeB, left: codeB, right: codeB },
      shading: { fill: BOX_FILL, type: ShadingType.CLEAR, color: "auto" },
      margins: { top: 80, bottom: 80, left: 120, right: 120 },
      children: lines.map((ln) => new Paragraph({ spacing: { after: 0, line: 220 },
        children: [new TextRun({ text: ln.length ? ln : " ", font: "Consolas", size: 15 })] })),
    })] })],
  }));
  appendix.push(p("", { after: 120 }));
}

// ---------- document ----------
const heading = (size, color, before, after, extra = {}) => ({
  run: { font: FONT, size, bold: true, color },
  paragraph: { spacing: { before, after }, keepNext: true, keepLines: true, ...extra },
});

const doc = new Document({
  creator: "CS-250 student",
  title: "CS-250 Lab 14 Open Ended Lab – Solution Report",
  styles: {
    default: { document: { run: { font: FONT, size: 22 } } },
    paragraphStyles: [
      { id: "Heading1", name: "Heading 1", basedOn: "Normal", next: "Normal", quickFormat: true,
        ...heading(24, NAVY, 240, 120, { outlineLevel: 0,
          border: { bottom: { style: BorderStyle.SINGLE, size: 4, color: "D0D0D0", space: 3 } } }) },
      { id: "Heading2", name: "Heading 2", basedOn: "Normal", next: "Normal", quickFormat: true,
        ...heading(23, NAVY, 240, 100, { outlineLevel: 1 }) },
      { id: "Heading3", name: "Heading 3", basedOn: "Normal", next: "Normal", quickFormat: true,
        ...heading(22, "000000", 160, 80, { outlineLevel: 2 }) },
    ],
  },
  numbering: { config: [{ reference: "bullets", levels: [{ level: 0, format: LevelFormat.BULLET, text: "\u2022",
    alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 540, hanging: 270 } } } }] }] },
  sections: [
    { properties: { page: { size: { width: 11906, height: 16838 },
        margin: { top: 1440, bottom: 1300, left: 1440, right: 1440, header: 700, footer: 600 } } },
      footers: { default: coverFooter }, headers: { default: new Header({ children: [new Paragraph("")] }) },
      children: cover },
    { properties: { page: { size: { width: 11906, height: 16838 },
        margin: { top: 1300, bottom: 1300, left: 1440, right: 1440, header: 700, footer: 600 },
        pageNumbers: { start: 1 } } },
      headers: { default: mainHeader }, footers: { default: mainFooter },
      children: [...manual, ...solution, ...closing, ...appendix] },
  ],
});

Packer.toBuffer(doc).then((buf) => { fs.writeFileSync(OUT, buf); console.log("wrote", OUT); });
