# Tài liệu Cấu hình Cloudflare Tunnel & Bảo mật Node-RED

Tài liệu này ghi lại các bước thiết lập Cloudflare Tunnel và cấu hình bảo mật/chuyển hướng (redirect) cho Node-RED được thực hiện vào ngày 20/06/2026.

---

## 1. Cài đặt Cloudflare Tunnel (`cloudflared`)

`cloudflared` được cài đặt trên Windows thông qua Windows Package Manager (`winget`):
```powershell
winget install Cloudflare.cloudflared
```

---

## 2. Cách chạy Cloudflare Tunnel (Quick Tunnel)

Mỗi khi mở máy tính và muốn chia sẻ Node-RED ra internet, bạn mở PowerShell hoặc Command Prompt và chạy lệnh sau:
```powershell
# Lưu ý: Cần refresh PATH nếu CMD/PowerShell chưa nhận lệnh
cloudflared tunnel --url http://localhost:1880
```
Sau khi chạy, Cloudflare sẽ cấp cho bạn một đường dẫn ngẫu nhiên dạng `https://xxxx.trycloudflare.com` hiển thị trên màn hình log.

---

## 3. Cấu hình bảo mật Node-RED

File cấu hình chính của Node-RED nằm tại: `C:\Users\quyang\.node-red\settings.js`.

### A. Đổi đường dẫn trang chỉnh sửa flow (Editor)
Trang sửa flow được chuyển từ trang chủ `/` sang `/admin` để tránh việc người ngoài truy cập trực tiếp:
* **Cấu hình trong `settings.js`**:
  ```javascript
  httpAdminRoot: '/admin',
  ```

### B. Cài mật khẩu đăng nhập Editor (`adminAuth`)
Mật khẩu đã được mã hóa bằng thuật toán Bcrypt và tích hợp vào cấu hình:
* **Thông tin đăng nhập**:
  * **Tài khoản**: `admin`
  * **Mật khẩu**: `RedTunnel2026!`
* **Cấu hình trong `settings.js`**:
  ```javascript
  adminAuth: {
      type: "credentials",
      users: [{
          username: "admin",
          password: "$2b$08$Kdxzry2XrtUCoYJtCONZ9.bO5bTKdPEip4jd3qMXx0ENMxkbXEAva",
          permissions: "*"
      }]
  },
  ```

---

## 4. Tự động chuyển hướng từ trang chủ `/` vào `/dashboard`

Để khi người khác vào link Cloudflare Tunnel (trang chủ `/`) sẽ tự động chuyển hướng thẳng đến Dashboard (không vào trang chỉnh sửa flow và không hiện thông báo đăng nhập):

1. **Bật tính năng HTTP Static**:
   * **Cấu hình trong `settings.js`**:
     ```javascript
     httpStatic: 'C:/Users/quyang/.node-red/static',
     ```
2. **Tạo file chuyển hướng**:
   * Đường dẫn: `C:\Users\quyang\.node-red\static\index.html`
   * Nội dung file `index.html`:
     ```html
     <!DOCTYPE html>
     <html>
     <head>
         <meta http-equiv="refresh" content="0; url=/dashboard">
         <script>window.location.href = '/dashboard';</script>
         <title>Redirecting...</title>
     </head>
     <body>
         <p>Redirecting to <a href="/dashboard">dashboard</a>...</p>
     </body>
     </html>
     ```

---

## 5. Các lệnh khởi động thủ công khi mở lại máy

Nếu bạn không cài chạy tự động, mỗi khi bật máy tính bạn hãy mở các cửa sổ PowerShell/CMD mới và chạy:

1. **Khởi động Node-RED**:
   ```powershell
   node-red
   # Hoặc dùng đường dẫn đầy đủ:
   node C:\Users\quyang\AppData\Roaming\npm\node_modules\node-red\red.js
   ```
2. **Khởi động Cloudflare Tunnel**:
   ```powershell
   cloudflared tunnel --url http://localhost:1880
   ```
