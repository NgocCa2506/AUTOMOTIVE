// ==================== SUPABASE CONFIGURATION ====================
const SUPABASE_URL = 'https://kwotzsdlqhtailbaqdfq.supabase.co';
const SUPABASE_KEY = 'sb_publishable_0uRaAaLQ9QWWHdTy5W31Zw_Lbek6Jr6';
const supabaseClient = supabase.createClient(SUPABASE_URL, SUPABASE_KEY);

// ==================== UI FUNCTIONS ====================

function updateFileName(input) {
    const textElem = document.getElementById('fileLabelText');
    if (input.files.length > 0) {
        textElem.innerHTML = `Đã chọn: <b>${input.files[0].name}</b>`;
    }
}

function setStatus(message, type = 'info') {
    const status = document.getElementById('status');
    const colors = {
        'info': '#d97706',
        'success': '#16a34a',
        'error': '#dc2626'
    };
    status.style.color = colors[type] || colors.info;
    status.innerText = message;
}

// ==================== DATABASE OPERATIONS ====================

// ==================== PHASE 9: firmware rows (ecu, version, hidden) ====================
// Pure helpers (also tested with node: python3 check_js.py runs test_database.js)

function normalizeVersion(v) {
    const m = String(v || '').trim().replace(/^mcu[1-3]-/i, '').replace(/^v/i, '').match(/^(\d{1,3})\.(\d{1,3})\.(\d{1,3})$/);
    if (!m) return null;
    if ([m[1], m[2], m[3]].some(x => Number(x) > 255)) return null;
    return `${Number(m[1])}.${Number(m[2])}.${Number(m[3])}`;
}

function parseOtaFileName(name) {
    const m = String(name || '').match(/ota_mcu([1-3])_v(\d{1,3}\.\d{1,3}\.\d{1,3})\.bin$/i);
    return m ? { ecu: Number(m[1]), version: normalizeVersion(m[2]) } : { ecu: 0, version: null };
}

/** ECU / version for a new row: form fields win, file name as fallback. Returns {ecu, version, error}. */
function firmwareRowFields(fileName, ecuField, versionField) {
    const fromName = parseOtaFileName(fileName);
    const ecu = Number(ecuField) >= 1 && Number(ecuField) <= 3 ? Number(ecuField) : fromName.ecu;
    const version = String(versionField || '').trim() ? normalizeVersion(versionField) : fromName.version;
    if (!/\.bin$/i.test(String(fileName || ''))) return { ecu, version, error: 'Chỉ nhận file .bin' };
    if (!ecu) return { ecu, version, error: 'Chưa chọn ECU (hoặc đặt tên file ota_mcuN_vX.Y.Z.bin)' };
    if (!version) return { ecu, version, error: 'Phiên bản phải dạng x.y.z (0..255)' };
    if (fromName.ecu && fromName.ecu !== ecu) return { ecu, version, error: `Tên file là của MCU${fromName.ecu}, khác ECU đã chọn` };
    if (fromName.version && fromName.version !== version) return { ecu, version, error: `Tên file là v${fromName.version}, khác phiên bản đã nhập` };
    return { ecu, version, error: null };
}

function escapeHtmlDb(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
}

async function fetchFiles() {
    const fileListElem = document.getElementById('fileList');

    const { data, error } = await supabaseClient
        .from('bin_files')
        .select('*')
        .order('created_at', { ascending: false });

    if (error) {
        fileListElem.innerHTML = `<li style="color: #dc2626; text-align: center;">Lỗi tải danh sách: ${escapeHtmlDb(error.message)}</li>`;
        return;
    }

    if (data.length === 0) {
        fileListElem.innerHTML = `<li style="text-align: center; color: #6b7280; font-size: 14px;">Chưa có file nào được upload.</li>`;
        return;
    }

    fileListElem.innerHTML = '';
    data.forEach(file => {
        const dateStr = new Date(file.created_at).toLocaleString('vi-VN');
        const hidden = !!file.hidden;
        const ecu = file.ecu || parseOtaFileName(file.name).ecu;
        const badge = hidden
            ? '<span style="background: #e5e7eb; color: #4b5563; padding: 3px 8px; border-radius: 4px; font-size: 11px; font-weight: 600;">Đã ẩn – chỉ dùng để khôi phục</span>'
            : '<span style="background: #d1fae5; color: #059669; padding: 3px 8px; border-radius: 4px; font-size: 11px; font-weight: 600;">Đang phát hành</span>';
        const li = document.createElement('li');
        li.className = 'file-item';
        li.innerHTML = `
            <div class="file-info">
                <span class="file-name">${escapeHtmlDb(file.name)} ${badge}</span>
                <span class="file-meta">${ecu ? 'MCU' + ecu : 'ECU ?'} • Phiên bản: <b>${escapeHtmlDb(file.version)}</b> • ${dateStr}</span>
            </div>
            <div class="file-actions">
                <a href="${escapeHtmlDb(file.file_url)}" target="_blank" class="btn-download">Tải xuống</a>
                <button class="btn-delete" onclick="setHidden(${Number(file.id)}, ${hidden ? 'false' : 'true'})">${hidden ? 'Hiện lại' : 'Ẩn'}</button>
            </div>
        `;
        fileListElem.appendChild(li);
    });
}

async function uploadFirmware() {
    const fileInput = document.getElementById('binFile');
    if (fileInput.files.length === 0) {
        setStatus('Vui lòng chọn một file .bin!', 'error');
        return;
    }
    const file = fileInput.files[0];
    const f = firmwareRowFields(file.name, document.getElementById('ecuInput').value, document.getElementById('versionInput').value);
    if (f.error) {
        setStatus(f.error, 'error');
        return;
    }
    const fileName = `${Date.now()}_${file.name}`;

    setStatus('Đang tải file lên Storage...', 'info');
    const { error: storageError } = await supabaseClient.storage.from('bin_files').upload(fileName, file);
    if (storageError) {
        setStatus('Lỗi upload Storage: ' + storageError.message, 'error');
        return;
    }
    const { data: publicURLData } = supabaseClient.storage.from('bin_files').getPublicUrl(fileName);

    setStatus('Đang lưu thông tin vào Database...', 'info');
    const { error: dbError } = await supabaseClient
        .from('bin_files')
        .insert([{ name: file.name, ecu: f.ecu, version: f.version, file_url: publicURLData.publicUrl, hidden: false, flag: 0 }]);

    if (dbError) {
        setStatus('Lỗi lưu Database: ' + dbError.message + ' (đã chạy supabase_phase9.sql chưa?)', 'error');
    } else {
        setStatus(`Thành công! MCU${f.ecu} v${f.version} – xe sẽ báo "Có bản cập nhật" nếu mới hơn bản đang chạy.`, 'success');
        fileInput.value = '';
        document.getElementById('fileLabelText').innerHTML = 'Kéo thả file vào đây hoặc <span>chọn file</span>';
        document.getElementById('versionInput').value = '';
        document.getElementById('ecuInput').value = '0';
        fetchFiles();
    }
}

/** Phase 9: old versions are hidden, never deleted (backup source of the gateway). */
async function setHidden(fileId, hidden) {
    if (hidden && !confirm('Ẩn phiên bản này? Xe sẽ không đề xuất nó nữa, nhưng vẫn dùng được để khôi phục.')) return;
    const { error } = await supabaseClient.from('bin_files').update({ hidden: hidden }).eq('id', fileId);
    if (error) setStatus('Lỗi cập nhật: ' + error.message, 'error');
    else { setStatus(hidden ? 'Đã ẩn.' : 'Đã hiện lại.', 'success'); fetchFiles(); }
}

async function sendToESP32(fileId, fileUrl, version, filename) {
    console.log('=== Marking file for ESP32 download ===');
    console.log('File ID:', fileId);
    console.log('URL:', fileUrl);
    console.log('Version:', version);

    setStatus('Đang đánh dấu file để ESP32 tự động tải...', 'info');

    try {
        // Chỉ cần update flag = 1 trong database
        // ESP32 sẽ tự động phát hiện và tải xuống
        const { error } = await supabaseClient
            .from('bin_files')
            .update({ flag: 1 })
            .eq('id', fileId);

        if (error) {
            throw error;
        }

        setStatus(`✓ Đã đánh dấu file! ESP32 sẽ tự động tải xuống trong vài giây.`, 'success');
        console.log('Flag updated to 1 for file ID:', fileId);

        // Refresh danh sách để hiển thị trạng thái mới
        setTimeout(() => fetchFiles(), 1000);

    } catch (error) {
        console.error('Error updating flag:', error);
        setStatus(`✗ Lỗi: ${error.message}`, 'error');
    }
}

// ==================== INITIALIZATION ====================
fetchFiles();

if (typeof module !== 'undefined') {
    module.exports = { normalizeVersion, parseOtaFileName, firmwareRowFields };
}
