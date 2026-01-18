/**
 * ESPAwakener - Web Application
 * Single Page Application for ESP32 Wake-on-LAN device
 */

// API Client
const API = {
    async get(endpoint) {
        try {
            const response = await fetch(`/api${endpoint}`);
            return await response.json();
        } catch (error) {
            console.error('API GET error:', error);
            return { success: false, error: error.message };
        }
    },
    
    async post(endpoint, data = {}) {
        try {
            const response = await fetch(`/api${endpoint}`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(data)
            });
            return await response.json();
        } catch (error) {
            console.error('API POST error:', error);
            return { success: false, error: error.message };
        }
    }
};

// Toast Notifications
function showToast(message, type = 'success') {
    const toast = document.createElement('div');
    toast.className = `toast ${type}`;
    toast.textContent = message;
    document.body.appendChild(toast);
    
    setTimeout(() => {
        toast.remove();
    }, 3000);
}

// Modal
const modal = {
    show(title, message, onConfirm) {
        document.getElementById('modal-title').textContent = title;
        document.getElementById('modal-message').textContent = message;
        document.getElementById('modal').classList.remove('hidden');
        
        const confirmBtn = document.getElementById('modal-confirm');
        const cancelBtn = document.getElementById('modal-cancel');
        
        const cleanup = () => {
            document.getElementById('modal').classList.add('hidden');
            confirmBtn.onclick = null;
            cancelBtn.onclick = null;
        };
        
        confirmBtn.onclick = () => {
            cleanup();
            onConfirm();
        };
        
        cancelBtn.onclick = cleanup;
    }
};

// Format bytes to human readable
function formatBytes(bytes) {
    if (bytes < 1024) return bytes + ' B';
    if (bytes < 1024 * 1024) return (bytes / 1024).toFixed(1) + ' KB';
    return (bytes / (1024 * 1024)).toFixed(1) + ' MB';
}

// Signal strength bars
function getSignalBars(rssi) {
    const bars = [
        { height: 4, active: rssi > -90 },
        { height: 8, active: rssi > -70 },
        { height: 12, active: rssi > -55 },
        { height: 16, active: rssi > -40 }
    ];
    
    return bars.map(b => 
        `<div class="signal-bar ${b.active ? 'active' : ''}" style="height: ${b.height}px"></div>`
    ).join('');
}

// Page Renderers
const pages = {
    // Home Page
    async home() {
        const result = await API.get('/system/info');
        
        if (!result.success) {
            return `<div class="card"><p>Error loading system info</p></div>`;
        }
        
        const d = result.data;
        return `
            <div class="card">
                <h2>
                    <svg viewBox="0 0 24 24" width="24" height="24" fill="currentColor">
                        <path d="M17 1.01L7 1c-1.1 0-2 .9-2 2v18c0 1.1.9 2 2 2h10c1.1 0 2-.9 2-2V3c0-1.1-.9-1.99-2-1.99zM17 19H7V5h10v14z"/>
                    </svg>
                    System Information
                </h2>
                <div class="info-grid">
                    <div class="info-item">
                        <div class="label">Chip Model</div>
                        <div class="value">${d.chip_model}</div>
                    </div>
                    <div class="info-item">
                        <div class="label">CPU Cores</div>
                        <div class="value">${d.cores}</div>
                    </div>
                    <div class="info-item">
                        <div class="label">Flash Size</div>
                        <div class="value">${formatBytes(d.flash_size)}</div>
                    </div>
                    <div class="info-item">
                        <div class="label">Free Heap</div>
                        <div class="value accent">${formatBytes(d.free_heap)}</div>
                    </div>
                    <div class="info-item">
                        <div class="label">Wi-Fi Mode</div>
                        <div class="value">${d.wifi_mode}</div>
                    </div>
                    <div class="info-item">
                        <div class="label">Station IP</div>
                        <div class="value">${d.sta_ip || 'Not connected'}</div>
                    </div>
                    <div class="info-item">
                        <div class="label">AP IP</div>
                        <div class="value">${d.ap_ip || 'N/A'}</div>
                    </div>
                    <div class="info-item">
                        <div class="label">Uptime</div>
                        <div class="value">${d.uptime}</div>
                    </div>
                    <div class="info-item">
                        <div class="label">Firmware</div>
                        <div class="value">v${d.firmware_version}</div>
                    </div>
                </div>
            </div>
        `;
    },
    
    // Wi-Fi Setup Page
    async wifi() {
        const statusResult = await API.get('/wifi/status');
        const status = statusResult.success ? statusResult.data : {};
        
        return `
            <div class="card">
                <h2>
                    <svg viewBox="0 0 24 24" width="24" height="24" fill="currentColor">
                        <path d="M1 9l2 2c4.97-4.97 13.03-4.97 18 0l2-2C16.93 2.93 7.08 2.93 1 9zm8 8l3 3 3-3c-1.65-1.66-4.34-1.66-6 0zm-4-4l2 2c2.76-2.76 7.24-2.76 10 0l2-2C15.14 9.14 8.87 9.14 5 13z"/>
                    </svg>
                    Wi-Fi Station
                </h2>
                <div style="margin-bottom: 16px;">
                    <span class="status ${status.sta_connected ? 'connected' : 'disconnected'}">
                        <span class="status-dot"></span>
                        ${status.sta_connected ? 'Connected to ' + status.sta_ssid : 'Disconnected'}
                    </span>
                </div>
                <button class="btn btn-primary" onclick="scanNetworks()">
                    <svg viewBox="0 0 24 24" width="16" height="16" fill="currentColor">
                        <path d="M17.65 6.35C16.2 4.9 14.21 4 12 4c-4.42 0-7.99 3.58-7.99 8s3.57 8 7.99 8c3.73 0 6.84-2.55 7.73-6h-2.08c-.82 2.33-3.04 4-5.65 4-3.31 0-6-2.69-6-6s2.69-6 6-6c1.66 0 3.14.69 4.22 1.78L13 11h7V4l-2.35 2.35z"/>
                    </svg>
                    Scan Networks
                </button>
                <div id="network-list" class="network-list" style="margin-top: 16px;"></div>
                <div id="wifi-connect-form" style="display: none; margin-top: 16px;">
                    <div class="form-group">
                        <label>Password</label>
                        <input type="password" id="wifi-password" placeholder="Enter password">
                    </div>
                    <button class="btn btn-success" onclick="connectWifi()">Connect</button>
                </div>
            </div>
            
            <div class="card">
                <h2>
                    <svg viewBox="0 0 24 24" width="24" height="24" fill="currentColor">
                        <path d="M12 11c-1.1 0-2 .9-2 2s.9 2 2 2 2-.9 2-2-.9-2-2-2zm6 2c0-3.31-2.69-6-6-6s-6 2.69-6 6c0 2.22 1.21 4.15 3 5.19l1-1.74c-1.19-.7-2-1.97-2-3.45 0-2.21 1.79-4 4-4s4 1.79 4 4c0 1.48-.81 2.75-2 3.45l1 1.74c1.79-1.04 3-2.97 3-5.19zM12 3C6.48 3 2 7.48 2 13c0 3.7 2.01 6.92 4.99 8.65l1-1.73C5.61 18.53 4 15.96 4 13c0-4.42 3.58-8 8-8s8 3.58 8 8c0 2.96-1.61 5.53-4 6.92l1 1.73c2.99-1.73 5-4.95 5-8.65 0-5.52-4.48-10-10-10z"/>
                    </svg>
                    Access Point Configuration
                </h2>
                <p style="color: var(--text-secondary); margin-bottom: 16px;">
                    Current AP: <strong>${status.ap_ssid || 'ESPAwakener-AP'}</strong>
                </p>
                <div class="form-group">
                    <label>AP SSID</label>
                    <input type="text" id="ap-ssid" placeholder="ESPAwakener-AP" value="${status.ap_ssid || ''}">
                </div>
                <div class="form-group">
                    <label>AP Password (min 8 characters)</label>
                    <input type="password" id="ap-password" placeholder="Enter new password">
                </div>
                <button class="btn btn-primary" onclick="configureAP()">Save AP Settings</button>
            </div>
        `;
    },
    
    // Magic Packet Page
    async wol() {
        const result = await API.get('/wol/list');
        const devices = result.success ? result.data.devices : [];
        
        let deviceList = '';
        if (devices.length === 0) {
            deviceList = '<p style="color: var(--text-secondary);">No devices configured</p>';
        } else {
            deviceList = devices.map(d => `
                <div class="device-item">
                    <div class="device-info">
                        <h4>${d.name}</h4>
                        <div class="mac">${d.mac}</div>
                        ${d.interval > 0 ? `<div class="interval">Auto-send every ${d.interval} min</div>` : ''}
                    </div>
                    <div class="device-actions">
                        <button class="btn btn-success btn-sm" onclick="sendWol('${d.mac}')">
                            Wake
                        </button>
                        <button class="btn btn-danger btn-sm" onclick="removeDevice('${d.mac}')">
                            Remove
                        </button>
                    </div>
                </div>
            `).join('');
        }
        
        return `
            <div class="card">
                <h2>
                    <svg viewBox="0 0 24 24" width="24" height="24" fill="currentColor">
                        <path d="M20 18c1.1 0 1.99-.9 1.99-2L22 6c0-1.1-.9-2-2-2H4c-1.1 0-2 .9-2 2v10c0 1.1.9 2 2 2H0v2h24v-2h-4zM4 6h16v10H4V6z"/>
                    </svg>
                    Configured Devices
                </h2>
                <div class="device-list" id="device-list">
                    ${deviceList}
                </div>
            </div>
            
            <div class="card">
                <h2>Add New Device</h2>
                <div class="form-group">
                    <label>Device Name</label>
                    <input type="text" id="device-name" placeholder="e.g., Gaming PC">
                </div>
                <div class="form-group">
                    <label>MAC Address</label>
                    <input type="text" id="device-mac" placeholder="XX:XX:XX:XX:XX:XX">
                </div>
                <div class="form-group">
                    <label>Auto-send Interval (minutes, 0 = manual only)</label>
                    <input type="number" id="device-interval" value="0" min="0">
                </div>
                <button class="btn btn-primary" onclick="addDevice()">Add Device</button>
            </div>
        `;
    },
    
    // System/Reboot Page
    async system() {
        return `
            <div class="card">
                <h2>
                    <svg viewBox="0 0 24 24" width="24" height="24" fill="currentColor">
                        <path d="M12 4V1L8 5l4 4V6c3.31 0 6 2.69 6 6 0 1.01-.25 1.97-.7 2.8l1.46 1.46C19.54 15.03 20 13.57 20 12c0-4.42-3.58-8-8-8zm0 14c-3.31 0-6-2.69-6-6 0-1.01.25-1.97.7-2.8L5.24 7.74C4.46 8.97 4 10.43 4 12c0 4.42 3.58 8 8 8v3l4-4-4-4v3z"/>
                    </svg>
                    System Controls
                </h2>
                <p style="color: var(--text-secondary); margin-bottom: 20px;">
                    Use these controls to restart the device or network stack.
                </p>
                <div style="display: flex; gap: 16px; flex-wrap: wrap;">
                    <button class="btn btn-primary" onclick="restartWifi()">
                        <svg viewBox="0 0 24 24" width="16" height="16" fill="currentColor">
                            <path d="M1 9l2 2c4.97-4.97 13.03-4.97 18 0l2-2C16.93 2.93 7.08 2.93 1 9zm8 8l3 3 3-3c-1.65-1.66-4.34-1.66-6 0zm-4-4l2 2c2.76-2.76 7.24-2.76 10 0l2-2C15.14 9.14 8.87 9.14 5 13z"/>
                        </svg>
                        Restart Wi-Fi
                    </button>
                    <button class="btn btn-danger" onclick="rebootDevice()">
                        <svg viewBox="0 0 24 24" width="16" height="16" fill="currentColor">
                            <path d="M13 3h-2v10h2V3zm4.83 2.17l-1.42 1.42C17.99 7.86 19 9.81 19 12c0 3.87-3.13 7-7 7s-7-3.13-7-7c0-2.19 1.01-4.14 2.58-5.42L6.17 5.17C4.23 6.82 3 9.26 3 12c0 4.97 4.03 9 9 9s9-4.03 9-9c0-2.74-1.23-5.18-3.17-6.83z"/>
                        </svg>
                        Reboot Device
                    </button>
                </div>
            </div>
        `;
    }
};

// Global state
let selectedNetwork = null;

// Navigation
async function navigate(page) {
    // Update active nav
    document.querySelectorAll('.sidebar a').forEach(a => {
        a.classList.toggle('active', a.dataset.page === page);
    });
    
    // Show loading
    const content = document.getElementById('content');
    content.innerHTML = '<div class="loading">Loading...</div>';
    
    // Render page
    if (pages[page]) {
        content.innerHTML = await pages[page]();
    }
}

// Wi-Fi Functions
async function scanNetworks() {
    const listEl = document.getElementById('network-list');
    listEl.innerHTML = '<div class="loading">Scanning...</div>';
    
    const result = await API.get('/wifi/scan');
    
    if (!result.success) {
        listEl.innerHTML = '<p style="color: var(--danger);">Scan failed</p>';
        return;
    }
    
    const networks = result.data.networks;
    if (networks.length === 0) {
        listEl.innerHTML = '<p>No networks found</p>';
        return;
    }
    
    listEl.innerHTML = networks.map(n => `
        <div class="network-item" onclick="selectNetwork('${n.ssid}', ${n.secure})">
            <div class="network-info">
                <span class="network-ssid">${n.ssid}</span>
                <span class="network-secure">${n.secure ? '🔒' : 'Open'}</span>
            </div>
            <div class="signal-strength">
                ${getSignalBars(n.rssi)}
            </div>
        </div>
    `).join('');
}

function selectNetwork(ssid, secure) {
    selectedNetwork = { ssid, secure };
    
    document.querySelectorAll('.network-item').forEach(el => {
        el.classList.toggle('selected', el.querySelector('.network-ssid').textContent === ssid);
    });
    
    const form = document.getElementById('wifi-connect-form');
    form.style.display = secure ? 'block' : 'block';
    
    if (!secure) {
        document.getElementById('wifi-password').value = '';
    }
}

async function connectWifi() {
    if (!selectedNetwork) {
        showToast('Please select a network', 'error');
        return;
    }
    
    const password = document.getElementById('wifi-password').value;
    
    showToast('Connecting...', 'success');
    
    const result = await API.post('/wifi/connect', {
        ssid: selectedNetwork.ssid,
        password: password
    });
    
    if (result.success) {
        showToast('Connected successfully!', 'success');
        setTimeout(() => navigate('wifi'), 1000);
    } else {
        showToast(result.error || 'Connection failed', 'error');
    }
}

async function configureAP() {
    const ssid = document.getElementById('ap-ssid').value;
    const password = document.getElementById('ap-password').value;
    
    if (!ssid) {
        showToast('Please enter AP SSID', 'error');
        return;
    }
    
    if (password.length < 8) {
        showToast('Password must be at least 8 characters', 'error');
        return;
    }
    
    const result = await API.post('/ap/config', { ssid, password });
    
    if (result.success) {
        showToast('AP configured successfully!', 'success');
    } else {
        showToast(result.error || 'Configuration failed', 'error');
    }
}

// WoL Functions
async function addDevice() {
    const name = document.getElementById('device-name').value;
    const mac = document.getElementById('device-mac').value;
    const interval = parseInt(document.getElementById('device-interval').value) || 0;
    
    if (!name || !mac) {
        showToast('Please fill in all fields', 'error');
        return;
    }
    
    const result = await API.post('/wol/add', { name, mac, interval });
    
    if (result.success) {
        showToast('Device added!', 'success');
        navigate('wol');
    } else {
        showToast(result.error || 'Failed to add device', 'error');
    }
}

async function removeDevice(mac) {
    modal.show('Remove Device', 'Are you sure you want to remove this device?', async () => {
        const result = await API.post('/wol/remove', { mac });
        
        if (result.success) {
            showToast('Device removed', 'success');
            navigate('wol');
        } else {
            showToast(result.error || 'Failed to remove device', 'error');
        }
    });
}

async function sendWol(mac) {
    const result = await API.post('/wol/send', { mac });
    
    if (result.success) {
        showToast('Magic packet sent!', 'success');
    } else {
        showToast(result.error || 'Failed to send packet', 'error');
    }
}

// System Functions
function restartWifi() {
    modal.show('Restart Wi-Fi', 'This will restart the Wi-Fi stack. You may lose connection temporarily.', async () => {
        const result = await API.post('/system/restart-wifi');
        
        if (result.success) {
            showToast('Wi-Fi restarting...', 'success');
        } else {
            showToast(result.error || 'Failed to restart Wi-Fi', 'error');
        }
    });
}

function rebootDevice() {
    modal.show('Reboot Device', 'Are you sure you want to reboot the device?', async () => {
        showToast('Rebooting...', 'success');
        await API.post('/system/reboot');
    });
}

// Initialize
document.addEventListener('DOMContentLoaded', () => {
    // Setup navigation
    document.querySelectorAll('.sidebar a').forEach(link => {
        link.addEventListener('click', (e) => {
            e.preventDefault();
            navigate(link.dataset.page);
        });
    });
    
    // Load home page
    navigate('home');
});
