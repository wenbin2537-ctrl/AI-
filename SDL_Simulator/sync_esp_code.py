# 同步代码到ESP32项目中
import os
import shutil

PATH_ESP_PROJECT = os.path.join(
    os.path.dirname(__file__), "..", "main", "photo", "widget"
)
SDL_CODE_PATH_CODE = os.path.join(os.path.dirname(__file__), "main")
SDL_CODE_PATH_INC = os.path.join(os.path.dirname(__file__), "main", "inc")

print(f"同步替换的路径为: {PATH_ESP_PROJECT}")

# 删除 PATH_ESP_PROJECT 目录下的所有文件，保留目录本身
if os.path.isdir(PATH_ESP_PROJECT):
    for filename in os.listdir(PATH_ESP_PROJECT):
        file_path = os.path.join(PATH_ESP_PROJECT, filename)
        if os.path.isfile(file_path):
            os.remove(file_path)
            print(f"已删除文件: {filename}")
else:
    print("指定路径不存在或不是目录")

# 复制文件
if os.path.isdir(SDL_CODE_PATH_CODE):
    for f in os.listdir(SDL_CODE_PATH_CODE):
        if f.endswith(".c") or f.endswith(".cpp") or f.endswith(".cc"):
            shutil.copy(os.path.join(SDL_CODE_PATH_CODE, f), os.path.join(PATH_ESP_PROJECT, f))
            print(f"已复制文件: {f}")

if os.path.isdir(SDL_CODE_PATH_INC):
    for f in os.listdir(SDL_CODE_PATH_INC):
        if f.endswith(".h"):
            shutil.copy(os.path.join(SDL_CODE_PATH_INC, f), os.path.join(PATH_ESP_PROJECT, f))
            print(f"已复制文件: {f}")
