from .config import ServerConfig
import json
import requests


class WeatherService:
    def __init__(self, cfg: ServerConfig) -> None:
        self.cfg = cfg

    def get_iot_adcode(self, ip: str):
        """根据IP获取ADCODE"""
        url = f"https://restapi.amap.com/v3/ip?key={self.cfg.gaode_api_key}&ip={ip}"
        resp = requests.get(url)
        if resp.status_code != 200:
            return None
        data = resp.json()
        if data.get("status") != "1":
            return None
        return data.get("adcode")

    def get_weather(self, adcode: str):
        """根据ADCODE获取天气"""
        url = f"https://restapi.amap.com/v3/weather/weatherInfo?key={self.cfg.gaode_api_key}&city={adcode}&extensions=base&output=json"
        print(f"get_weather URL = {url}")
        resp = requests.get(url)
        if resp.status_code != 200:
            return None
        data = resp.json()
        if data.get("status") != "1":
            return None
        return data.get("lives")[0]



def get_word_every_day():
    """获取每日一句"""
    url = "https://api.xygeng.cn/openapi/one"
    resp = requests.get(url)
    if resp.status_code != 200:
        return None
    data = resp.json()
    if data.get("code") != 200:
        return None
    data = data.get("data")
    return {
        "word": data.get("content"),
        "form": data.get("origin"),
        "tag": data.get("tag"),
    }
