import { initializeApp } from 'firebase/app';
import {
  getAuth,
  GoogleAuthProvider,
  onAuthStateChanged,
  signInWithPopup,
  signOut,
} from 'firebase/auth';
import {
  doc,
  getDoc,
  getFirestore,
  serverTimestamp,
  setDoc,
} from 'firebase/firestore';
import firebaseConfig from '../firebase-applet-config.json';

const OperationType = {
  GET: 'get',
  WRITE: 'write',
};

const app = initializeApp(firebaseConfig);
const db = getFirestore(app, firebaseConfig.firestoreDatabaseId);
const auth = getAuth(app);
const provider = new GoogleAuthProvider();

function handleFirestoreError(error, operationType, path) {
  const u = auth.currentUser;
  const errInfo = {
    error: error instanceof Error ? error.message : String(error),
    operationType,
    path,
    authInfo: {
      userId: u?.uid ?? null,
      email: u?.email ?? null,
      emailVerified: u?.emailVerified ?? null,
      isAnonymous: u?.isAnonymous ?? null,
      tenantId: u?.tenantId ?? null,
      providerInfo:
        u?.providerData?.map((p) => ({
          providerId: p.providerId,
          email: p.email,
        })) || [],
    },
  };
  console.error('Firestore Error:', JSON.stringify(errInfo));
  throw new Error(JSON.stringify(errInfo));
}

function clampInt(val, min, max, fallback) {
  const n = Number.isFinite(Number(val)) ? Math.trunc(Number(val)) : fallback;
  return Math.max(min, Math.min(max, n));
}

function notifyWasmAuth(signedIn, name, status) {
  if (window.Module && typeof window.Module.ccall === 'function') {
    try {
      window.Module.ccall(
        'NetrunnersSetCloudAuth',
        null,
        ['number', 'string', 'string'],
        [signedIn ? 1 : 0, name || '', status || '']
      );
    } catch (e) {
      console.warn('WASM auth sync pending:', e);
    }
  }
}

function applySaveToWasm(data) {
  if (!data || !window.Module || typeof window.Module.ccall !== 'function') return;
  try {
    window.Module.ccall(
      'NetrunnersApplyCloudSave',
      null,
      [
        'number', 'number', 'number',
        'number', 'number', 'number', 'number',
        'number', 'number', 'number',
        'number', 'number', 'number',
      ],
      [
        clampInt(data.origin, 0, 3, 2),
        clampInt(data.osProfile, 0, 2, 0),
        clampInt(data.wallpaperIdx, 0, 6, 0),
        clampInt(data.credits, 0, 10000000, 600),
        clampInt(data.cred, 0, 1000000, 25),
        clampInt(data.ram, 1, 256, 11),
        clampInt(data.iceBreak, 1, 256, 14),
        clampInt(data.stealth, 1, 256, 15),
        clampInt(data.heat, 0, 100, 5),
        clampInt(data.hacksDone, 0, 100000, 0),
        clampInt(data.guardsKilled, 0, 100000, 0),
        clampInt(data.guardsKnockedOut, 0, 100000, 0),
        clampInt(data.limbsSevered, 0, 100000, 0),
      ]
    );
  } catch (e) {
    console.warn('WASM save apply failed:', e);
  }
}

function updateDomAuthUI(user, statusText, showPopupFallback = false) {
  const btn = document.getElementById('googleAuthBtn');
  const label = document.getElementById('cloudLabel');
  const fallback = document.getElementById('popupFallbackLink');

  if (btn) {
    btn.textContent = user ? '[ SIGN OUT ]' : '[ GOOGLE LOGIN ]';
  }
  if (label) {
    label.textContent = user
      ? `${user.displayName || user.email || 'RUNNER'} // ${statusText}`
      : statusText;
  }
  if (fallback) {
    if (showPopupFallback) {
      fallback.href = window.location.href;
      fallback.style.display = 'inline-block';
    } else {
      fallback.style.display = 'none';
    }
  }
}

let cachedProfile = null;
let lastAuthStatus = 'LOCAL MODE';

async function loadCloudProfile(user) {
  const path = `profiles/${user.uid}`;
  try {
    const snap = await getDoc(doc(db, 'profiles', user.uid));
    if (snap.exists()) {
      cachedProfile = snap.data();
      lastAuthStatus = 'CLOUD SAVE LOADED';
      updateDomAuthUI(user, lastAuthStatus);
      notifyWasmAuth(true, user.displayName || user.email || 'RUNNER', lastAuthStatus);
      applySaveToWasm(cachedProfile);
    } else {
      lastAuthStatus = 'SIGNED IN // READY TO SAVE';
      updateDomAuthUI(user, lastAuthStatus);
      notifyWasmAuth(true, user.displayName || user.email || 'RUNNER', lastAuthStatus);
    }
  } catch (err) {
    const msg = err instanceof Error ? err.message : String(err);
    if (msg.includes('Missing or insufficient permissions')) {
      handleFirestoreError(err, OperationType.GET, path);
    }
    lastAuthStatus = 'CLOUD SYNC ERROR';
    updateDomAuthUI(user, lastAuthStatus);
  }
}

async function signInGoogle() {
  const standaloneUrl = new URL(window.location.href);
  if (standaloneUrl.hostname === '127.0.0.1') {
    standaloneUrl.hostname = 'localhost';
    window.location.replace(standaloneUrl.toString());
    return null;
  }
  try {
    const res = await signInWithPopup(auth, provider);
    return res.user;
  } catch (err) {
    const code = err?.code || '';
    const needExternal =
      window.self !== window.top ||
      code === 'auth/popup-blocked' ||
      code === 'auth/popup-closed-by-user' ||
      code === 'auth/cancelled-popup-request' ||
      code === 'auth/unauthorized-domain';
    updateDomAuthUI(null, code || 'SIGN-IN BLOCKED', needExternal);
    notifyWasmAuth(false, '', code || 'POPUP BLOCKED');
    return null;
  }
}

async function saveProfile(jsonStr, forceSignin) {
  let user = auth.currentUser;
  if (!user && forceSignin) {
    user = await signInGoogle();
  }
  if (!user) return;

  let raw = {};
  try {
    raw = JSON.parse(jsonStr || '{}');
  } catch {
    return;
  }

  const displayName = (user.displayName || user.email || 'RUNNER').slice(0, 100);
  const payload = {
    uid: user.uid,
    displayName,
    origin: clampInt(raw.origin, 0, 3, 2),
    osProfile: clampInt(raw.osProfile, 0, 2, 0),
    wallpaperIdx: clampInt(raw.wallpaperIdx, 0, 6, 0),
    credits: clampInt(raw.credits, 0, 10000000, 600),
    cred: clampInt(raw.cred, 0, 1000000, 25),
    ram: clampInt(raw.ram, 1, 256, 11),
    iceBreak: clampInt(raw.iceBreak, 1, 256, 14),
    stealth: clampInt(raw.stealth, 1, 256, 15),
    heat: clampInt(raw.heat, 0, 100, 5),
    hacksDone: clampInt(raw.hacksDone, 0, 100000, 0),
    guardsKilled: clampInt(raw.guardsKilled, 0, 100000, 0),
    guardsKnockedOut: clampInt(raw.guardsKnockedOut, 0, 100000, 0),
    limbsSevered: clampInt(raw.limbsSevered, 0, 100000, 0),
    updatedAt: serverTimestamp(),
  };

  const path = `profiles/${user.uid}`;
  try {
    await setDoc(doc(db, 'profiles', user.uid), payload);
    lastAuthStatus = 'SAVED TO CLOUD';
    updateDomAuthUI(user, lastAuthStatus);
    notifyWasmAuth(true, displayName, lastAuthStatus);
  } catch (err) {
    const msg = err instanceof Error ? err.message : String(err);
    if (msg.includes('Missing or insufficient permissions')) {
      handleFirestoreError(err, OperationType.WRITE, path);
    }
    lastAuthStatus = 'SAVE FAILED';
    updateDomAuthUI(user, lastAuthStatus);
  }
}

onAuthStateChanged(auth, (user) => {
  if (user) {
    loadCloudProfile(user);
  } else {
    cachedProfile = null;
    lastAuthStatus = 'LOCAL MODE';
    updateDomAuthUI(null, lastAuthStatus, false);
    notifyWasmAuth(false, '', 'OFFLINE // CLICK GOOGLE LOGIN');
  }
});

window.NetrunnersCloud = {
  signInOrOut: async () => {
    if (auth.currentUser) {
      await signOut(auth);
    } else {
      await signInGoogle();
    }
  },
  saveProfile,
  onWasmReady: () => {
    const u = auth.currentUser;
    if (u) {
      notifyWasmAuth(true, u.displayName || u.email || 'RUNNER', lastAuthStatus);
      if (cachedProfile) applySaveToWasm(cachedProfile);
    }
  },
};
