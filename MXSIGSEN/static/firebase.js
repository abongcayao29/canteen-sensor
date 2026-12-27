
import { initializeApp } from "https://www.gstatic.com/firebasejs/13.4.0/firebase-app.js";

import {
    getDatabase,
    ref,
    onValue
} from "https://www.gstatic.com/firebasejs/13.4.0/firebase-database.js";

// Firebase configuration
const firebaseConfig = {
    apiKey: "AIzaSyDgZfzJJLNHb5GhgyJ-poutkMw9ej1ExnQ",
    authDomain: "canteen-sensor.firebaseapp.com",
    databaseURL: "https://canteen-sensor-default-rtdb.asia-southeast1.firebasedatabase.app",
    projectId: "canteen-sensor",
    storageBucket: "canteen-sensor.firebasestorage.app",
    messagingSenderId: "925625580657",
    appId: "1:925625580657:web:00c55ab905cad381b12fd0"
};

// Initialize Firebase
const app = initializeApp(firebaseConfig);
const db = getDatabase(app);

// HTML elements
const tablesGrid = document.getElementById("tablesGrid");
const stallsGrid = document.getElementById("stallsGrid");

const tableCount = document.getElementById("tableCount");
const stallCount = document.getElementById("stallCount");

const availableCount = document.getElementById("availableCount");
const openCount = document.getElementById("openCount");

const lastSync = document.getElementById("lastSync");

const connectionIndicator = document.getElementById("connectionIndicator");
const connectionText = document.getElementById("connectionText");

// Convert table1 into Table 1
function formatName(id) {
    return String(id)
        .replace(/[_-]+/g, " ")
        .replace(/([a-z])(\d)/gi, "$1 $2")
        .replace(/\b\w/g, letter => letter.toUpperCase());
}

// Normalize statuses
function getStatus(value, allowedStatuses) {
    const rawStatus =
        value && typeof value === "object"
            ? value.status
            : value;

    const status = String(rawStatus ?? "").trim().toLowerCase();

    return allowedStatuses.includes(status) ? status : "unknown";
}

// Prevent database values from being treated as HTML
function escapeHTML(value) {
    return String(value).replace(/[&<>"']/g, character => ({
        "&": "&amp;",
        "<": "&lt;",
        ">": "&gt;",
        '"': "&quot;",
        "'": "&#039;"
    })[character]);
}

// Create a status card
function createCard(id, status, type) {
    const name = escapeHTML(formatName(id));

    const isTable = type === "table";
    const icon = isTable ? "▦" : "✳";
    const description = isTable
        ? "Canteen seating area"
        : "Food stall operating status";

    const label = status === "unknown"
        ? "No data"
        : status.charAt(0).toUpperCase() + status.slice(1);

    return `
        <article class="status-card">
            <div class="card-top">
                <div class="item-icon ${isTable ? "table" : "stall"}">
                    ${icon}
                </div>

                <span class="status-pill ${status}">
                    <span class="status-dot"></span>
                    ${label}
                </span>
            </div>

            <div class="card-bottom">
                <h3>${name}</h3>
                <p>${description}</p>
            </div>
        </article>
    `;
}

// Display all items in a section
function renderCards(grid, items, type, allowedStatuses) {
    const entries = Object.entries(items || {});

    if (entries.length === 0) {
        grid.innerHTML = `
            <p class="empty-message">No data available yet.</p>
        `;
        return [];
    }

    const processed = entries.map(([id, value]) => ({
        id,
        status: getStatus(value, allowedStatuses)
    }));

    grid.innerHTML = processed
        .map(item => createCard(item.id, item.status, type))
        .join("");

    return processed;
}

// Listen for changes in Firebase
const rootRef = ref(db, "/");

onValue(
    rootRef,

    (snapshot) => {
        const data = snapshot.val() || {};

        // Render table cards
        const tables = renderCards(
            tablesGrid,
            data.tables,
            "table",
            ["available", "occupied"]
        );

        // Render stall cards
        const stalls = renderCards(
            stallsGrid,
            data.stalls,
            "stall",
            ["open", "closed"]
        );

        // Update totals
        tableCount.textContent = tables.length;
        stallCount.textContent = stalls.length;

        // Count available tables and open stalls
        const availableTables = tables.filter(
            item => item.status === "available"
        ).length;

        const openStalls = stalls.filter(
            item => item.status === "open"
        ).length;

        availableCount.textContent = availableTables;
        openCount.textContent = openStalls;

        // Update last sync time
        lastSync.textContent = new Date().toLocaleTimeString();

        // Update connection indicator
        connectionIndicator.classList.remove("connecting", "offline");
        connectionIndicator.classList.add("connected");

        connectionText.textContent = "Firebase Connected";

        console.log("Firebase data updated:", data);
    },

    (error) => {
        console.error("Firebase connection error:", error);

        connectionIndicator.classList.remove("connecting", "connected");
        connectionIndicator.classList.add("offline");

        connectionText.textContent = "Connection Error";
    }
);
