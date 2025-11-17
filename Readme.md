Week 1 - IT3323

## Giới thiệu
Chương trình `indexer` đọc nội dung một tệp văn bản, xử lý và hiển thị
thông tin theo yêu cầu của bài tập tuần 1 môn IT3323.

## Build
```bash
make
```

## Chạy chương trình
```bash
make run FILE=alice30.txt
```
- Tham số `FILE` là tên tệp đầu vào; mặc định là `vanban.txt`.
- Có thể thay thế bằng bất kỳ tệp văn bản khác trong thư mục.
- Kết quả vừa in ra màn hình, vừa được ghi vào `index_output.txt`.

## Dọn dẹp
```bash
make clean
```