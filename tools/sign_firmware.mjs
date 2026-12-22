#!/usr/bin/env node
// NEXUSWAVE-HMI-LOCAL - signs a firmware image of the screen on the computer of the maintainer. The private key stays outside every repository.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
//   node tools/sign_firmware.mjs --key FILE nexuswave-hmi-local-X.Y.Z-<board>.bin     writes <image>.sig.json beside it
//
// The key is the one that signs the update packages of NEXUSWAVE-SERVER (made with its tools/sign_package.mjs); its public half is in core/update_trust.hpp.
// The file that is signed has the shape of theirs, with the component "hmi-local-<board>".

import { createHash, createPrivateKey, sign } from "node:crypto";
import { readFileSync, writeFileSync } from "node:fs";
import { basename } from "node:path";

const fail = (message) => {
  console.error(message);
  process.exit(1);
};
const args = process.argv.slice(2);
if (args.length !== 3 || args[0] !== "--key") fail("usage: sign_firmware.mjs --key FILE nexuswave-hmi-local-X.Y.Z-<board>.bin");

const [, keyFile, imageFile] = args;
const named = /^nexuswave-hmi-local-([0-9]{1,6}\.[0-9]{1,6}\.[0-9]{1,6})-(jc1060-rev[13]-(?:new|old)panel)\.bin$/.exec(basename(imageFile));
if (named === null) fail("the image is named nexuswave-hmi-local-X.Y.Z-jc1060-rev<1|3>-<new|old>panel.bin");
const [, version, board] = named;

const image = readFileSync(imageFile);
// The description of the application follows the header of the image (24 bytes) and of its first segment (8): version at 0x30, project at 0x50.
const text = (offset) => image.subarray(offset, offset + 32).toString("latin1").split("\0")[0];
if (image.length < 0x70 || image[0] !== 0xe9 || text(0x50) !== "nexuswave_hmi") fail("this is not an image of NEXUSWAVE-HMI-LOCAL (give the application image, not the complete one)");
if (text(0x30) !== version) fail(`the image carries version ${text(0x30)}, its name says ${version}`);

const component = `hmi-local-${board}`;
const sha256 = createHash("sha256").update(image).digest("hex");
const signature = sign(null, Buffer.from(`nexuswave-pkg/1|${component}|${version}|${sha256}`), createPrivateKey(readFileSync(keyFile))).toString("hex");
writeFileSync(`${imageFile}.sig.json`, `${JSON.stringify({ schema: "nexuswave-update/1", component, version, sha256, signature }, null, 2)}\n`);
console.log(`${imageFile}.sig.json written`);
