// Hex to Bin helper
function hex2bin(hex) {
    var bytes = [];
    for (var i = 0; i < hex.length - 1; i += 2)
        bytes.push(parseInt(hex.substr(i, 2), 16));
    return bytes;
}

// Base64 helper
var Base64 = {
    _keyStr: "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=",
    decode: function(e) {
        var t = "";
        var n, r, i;
        var s, o, u, a;
        var f = 0;
        e = e.replace(/[^A-Za-z0-9\+\/\=]/g, "");
        while (f < e.length) {
            s = this._keyStr.indexOf(e.charAt(f++));
            o = this._keyStr.indexOf(e.charAt(f++));
            u = this._keyStr.indexOf(e.charAt(f++));
            a = this._keyStr.indexOf(e.charAt(f++));
            n = (s << 2) | (o >> 4);
            r = ((o & 15) << 4) | (u >> 2);
            i = ((u & 3) << 6) | a;
            t = t + String.fromCharCode(n);
            if (u != 64) {
                t = t + String.fromCharCode(r)
            }
            if (a != 64) {
                t = t + String.fromCharCode(i)
            }
        }
        return t; // Returns binary string
    },
    encode: function(e) {
        var t = "";
        var n, r, i, s, o, u, a;
        var f = 0;
        while (f < e.length) {
            n = e.charCodeAt(f++);
            r = e.charCodeAt(f++);
            i = e.charCodeAt(f++);
            s = n >> 2;
            o = ((n & 3) << 4) | (r >> 4);
            u = ((r & 15) << 2) | (i >> 6);
            a = i & 63;
            if (isNaN(r)) {
                u = a = 64
            } else if (isNaN(i)) {
                a = 64
            }
            t = t + this._keyStr.charAt(s) + this._keyStr.charAt(o) + this._keyStr.charAt(u) + this._keyStr.charAt(a)
        }
        return t
    }
};

/*
 * Secure Hash Algorithm (SHA1)
 */
function sha1(msg) {
    function f(t, b, c, d) {
        if (t < 20) return (b & c) | ((~b) & d);
        if (t < 40) return b ^ c ^ d;
        if (t < 60) return (b & c) | (b & d) | (c & d);
        return b ^ c ^ d;
    }

    function S(x, n) {
        return (x << n) | (x >>> (32 - n));
    }

    var K = [0x5A827999, 0x6ED9EBA1, 0x8F1BBCDC, 0xCA62C1D6];
    var H = [0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0];

    // Padding
    msg += String.fromCharCode(0x80);
    var l = msg.length / 4 + 2;
    var N = Math.ceil(l / 16);
    var M = new Array(N);
    for (var i = 0; i < N; i++) {
        M[i] = new Array(16);
        for (var j = 0; j < 16; j++) {
            M[i][j] = (msg.charCodeAt(i * 64 + j * 4) << 24) |
                (msg.charCodeAt(i * 64 + j * 4 + 1) << 16) |
                (msg.charCodeAt(i * 64 + j * 4 + 2) << 8) |
                (msg.charCodeAt(i * 64 + j * 4 + 3));
        }
    }
    M[N - 1][14] = ((msg.length - 1) * 8) / Math.pow(2, 32);
    M[N - 1][14] = Math.floor(M[N - 1][14]);
    M[N - 1][15] = ((msg.length - 1) * 8) & 0xffffffff;

    for (var i = 0; i < N; i++) {
        var W = new Array(80);
        for (var t = 0; t < 16; t++) W[t] = M[i][t];
        for (var t = 16; t < 80; t++) W[t] = S(W[t - 3] ^ W[t - 8] ^ W[t - 14] ^ W[t - 16], 1);

        var A = H[0],
            B = H[1],
            C = H[2],
            D = H[3],
            E = H[4];

        for (var t = 0; t < 80; t++) {
            var T = (S(A, 5) + f(t, B, C, D) + E + W[t] + K[Math.floor(t / 20)]) & 0xffffffff;
            E = D;
            D = C;
            C = S(B, 30);
            B = A;
            A = T;
        }

        H[0] = (H[0] + A) & 0xffffffff;
        H[1] = (H[1] + B) & 0xffffffff;
        H[2] = (H[2] + C) & 0xffffffff;
        H[3] = (H[3] + D) & 0xffffffff;
        H[4] = (H[4] + E) & 0xffffffff;
    }

    var result = "";
    for (var i = 0; i < 5; i++) {
        result += String.fromCharCode(H[i] >>> 24 & 0xFF);
        result += String.fromCharCode(H[i] >>> 16 & 0xFF);
        result += String.fromCharCode(H[i] >>> 8 & 0xFF);
        result += String.fromCharCode(H[i] & 0xFF);
    }
    return result; // Returns binary string
}

function hmac_sha1(key, message) {
    if (key.length > 64)
        key = sha1(key);
        
    // Pad key to 64 bytes
    var k_ipad = new Array(64);
    var k_opad = new Array(64);
    
    for (var i = 0; i < 64; i++) {
        var k = (i < key.length) ? key.charCodeAt(i) : 0;
        k_ipad[i] = k ^ 0x36;
        k_opad[i] = k ^ 0x5c;
    }

    var ipad_str = "";
    var opad_str = "";
    for(var i=0; i<64; i++) {
        ipad_str += String.fromCharCode(k_ipad[i]);
        opad_str += String.fromCharCode(k_opad[i]);
    }
    
    var inner = sha1(ipad_str + message);
    var outer = sha1(opad_str + inner);
    
    return outer; // Binary string
}


export function getOneNetToken(productId, deviceName, accessKey) {
    // 1. Parameters
    var expiration = Math.floor(Date.now() / 1000) + 3600 * 24; // 24 Hours
    var method = 'sha1';
    // 恢复为产品级资源路径，确保鉴权通过
    var res = 'products/' + productId; 
    var version = '2018-10-31';

    // 2. Decode Access Key (Base64 -> Binary String)
    var key = Base64.decode(accessKey);

    // 3. String to Sign
    var stringToSign = expiration + '\n' + method + '\n' + res + '\n' + version;

    // 4. HMAC-SHA1
    var signBin = hmac_sha1(key, stringToSign);

    // 5. Encode Signature (Binary String -> Base64)
    var sign = Base64.encode(signBin);

    // 6. Assemble Token
    var token = 'version=' + version + '&res=' + encodeURIComponent(res) + '&et=' + expiration + '&method=' + method + '&sign=' + encodeURIComponent(sign);
    
    return token;
}