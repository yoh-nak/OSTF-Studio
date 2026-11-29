#pragma once

namespace ostfstudio {
// Web text primitives used by the SDK in JUCE's embedded JavaScript engine.
inline constexpr auto sdkJavascriptText = R"js(
if (!Object.hasOwn) Object.hasOwn = (object, key) => Object.prototype.hasOwnProperty.call(object, key);
if (!Array.prototype.at) Object.defineProperty(Array.prototype, "at", { value(index) {
    const offset = Math.trunc(Number(index)) || 0;
    return this[offset < 0 ? this.length + offset : offset];
} });
class TextEncoder {
    encode(text) {
        const binary = unescape(encodeURIComponent(text));
        const bytes = new Uint8Array(binary.length);
        for (let i = 0; i < bytes.length; ++i) bytes[i] = binary.charCodeAt(i);
        return bytes;
    }
}
class TextDecoder {
    decode(bytes) {
        const chunks = [];
        for (let i = 0; i < bytes.length; i += 4096)
            chunks.push(String.fromCharCode(...bytes.subarray(i, i + 4096)));
        return decodeURIComponent(escape(chunks.join("")));
    }
}
)js";
}
