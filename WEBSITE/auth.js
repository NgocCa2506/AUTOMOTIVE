// Authentication helper functions

function getUserRole() {
    return localStorage.getItem('userRole');
}

function isLoggedIn() {
    return localStorage.getItem('userRole') !== null;
}

function isAdmin() {
    return getUserRole() === 'admin';
}

function isUser() {
    return getUserRole() === 'user';
}

function logout() {
    localStorage.removeItem('userRole');
    localStorage.removeItem('loginTime');
    window.location.href = 'login.html';
}

function requireAuth(requiredRole) {
    if (!isLoggedIn()) {
        window.location.href = 'login.html';
        return false;
    }

    if (requiredRole && getUserRole() !== requiredRole) {
        alert('Bạn không có quyền truy cập trang này!');
        window.location.href = getUserRole() === 'admin' ? 'admin.html' : 'user.html';
        return false;
    }

    return true;
}

function addLogoutButton() {
    const role = getUserRole();
    const roleText = role === 'admin' ? 'Quản lý' : 'Người dùng';

    const logoutHtml = `
        <div style="position: fixed; top: 20px; right: 20px; background: white; padding: 10px 15px; border-radius: 8px; box-shadow: 0 2px 8px rgba(0,0,0,0.1); display: flex; align-items: center; gap: 10px; z-index: 1000;">
            <span style="font-size: 12px; color: #666;">
                ${role === 'admin' ? '👨‍💼' : '👤'} <strong>${roleText}</strong>
            </span>
            <button onclick="logout()" style="padding: 5px 12px; background: #ef4444; color: white; border: none; border-radius: 5px; cursor: pointer; font-size: 12px; font-weight: 600;">
                🚪 Đăng xuất
            </button>
        </div>
    `;

    document.body.insertAdjacentHTML('beforeend', logoutHtml);
}
