import requests
import base64
from .config import TTSConfig
import json


class TTSUtil:
    def __init__(self, config: TTSConfig):
        self.config = config
        self.session = requests.Session()
        self.headers = {
            "X-Api-App-Id": config.app_id,
            "X-Api-Access-Key": config.access_key,
            "X-Api-Resource-Id": "seed-tts-1.0",
            "Content-Type": "application/json",
            "Connection": "keep-alive",
        }

    def tts(self, text: str) -> bytes:
        data = {
            "user": {"uid": "ID1"},
            "req_params": {
                "text": text,
                "speaker": "zh_female_linjianvhai_moon_bigtts",
                "audio_params": {
                    "format": "ogg_opus",
                    "sample_rate": 16000,
                    "emotion": "magnetic",
                    "disable_markdown_filter": True,
                },
            },
        }
        response = self.session.post(
            "https://openspeech.bytedance.com/api/v3/tts/unidirectional",
            json=data,
            headers=self.headers,
            stream=True,
        )
        audio_data = bytearray()
        total_audio_size = 0
        for chunk in response.iter_lines(decode_unicode=True):
            if not chunk:
                continue
            data = json.loads(chunk)

            if data.get("code", 0) == 0 and "data" in data and data["data"]:
                chunk_audio = base64.b64decode(data["data"])
                audio_size = len(chunk_audio)
                total_audio_size += audio_size
                audio_data.extend(chunk_audio)
                continue
            if data.get("code", 0) == 0 and "sentence" in data and data["sentence"]:
                print("sentence_data:", data)
                continue
            if data.get("code", 0) == 20000000:
                break
            if data.get("code", 0) > 0:
                print(f"error response:{data}")
                break
        if audio_data:
            print(f"total_audio_size:{total_audio_size}")
        else:
            raise Exception("no audio data")
        return audio_data
