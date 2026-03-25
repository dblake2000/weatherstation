from pymongo import MongoClient
from time import time

class DB:
    def __init__(self, config):
        self.server = config.DB_SERVER
        self.port = int(config.DB_PORT)
        self.tls = False
        # Case A: No-auth connection
        self.client = MongoClient(f"mongodb://{self.server}:{self.port}", tls=self.tls)
        self.db = self.client.ELET2415
        self.collection = self.db.climo

    def addUpdate(self, data):
        try:
            if "timestamp" not in data:
                data["timestamp"] = int(time())
            self.collection.insert_one(data)
            print("DB: Record Saved Successfully")
            return True
        except Exception as e:
            if "duplicate" not in str(e):
                print(f"DB Error: {e}")
            return False

    def getAllInRange(self, start, end):
        return list(self.collection.find(
            {"timestamp": {"$gte": int(start), "$lte": int(end)}},
            {"_id": 0}
        ).sort("timestamp", 1))