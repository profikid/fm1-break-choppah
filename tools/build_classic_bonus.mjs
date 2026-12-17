#!/usr/bin/env node
/* Build the public .chpk from the six-break CHB1 bank made by prep_breaks.py. */
import { readFile, writeFile } from "node:fs/promises";
import { buildPack, parsePack } from "../app/site/chpk.js";

const [input, output] = process.argv.slice(2);
if (!input || !output) throw new Error("usage: node tools/build_classic_bonus.mjs BANK.bin OUTPUT.chpk");
const bank = new Uint8Array(await readFile(input));
const bytes = buildPack({ bank, meta: {
  id: "b06a4d4e-6a4d-4a3f-9f2a-6b2d0c4a2026",
  name: "CLASSIC BREAKS",
  author: "CHOPPAH",
  author_full: "CHOPPAH",
  description: "Six classic funk and breakbeat breaks: The Worm, Cold Sweat, Hot Pants, Sport, Life Could and New Day.",
  tags: ["classics", "breaks", "funk"],
} });
const pack = parsePack(bytes);
const expected = ["THE WORM", "COLD SWEAT", "HOT PANTS", "SPORT", "LIFE COULD", "NEW DAY"];
const actual = pack.slots.map((slot) => slot.name);
if (JSON.stringify(actual) !== JSON.stringify(expected)) {
  throw new Error(`Classic Breaks contents differ: ${actual.join(", ")}`);
}
await writeFile(output, bytes);
console.log(`wrote ${output}: ${pack.slots.length} breaks, ${bytes.length} bytes (${pack.meta.name})`);
