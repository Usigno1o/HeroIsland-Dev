
from whisper import answer, retrieve, DATA

class Chat:
    def test_paraphrases(self):
        cases = {
            "greet":["在吗？","兄弟在不在","hi","哈喽呀"],
            "activity":["你在忙啥呢？","你干嘛呢","在吗，忙啥呢"],
            "place":["人在哪儿啊","发个定位","什么地图"],
            "level":["多少级了"],
            "team":["咱俩组个队吧","一起刷怪吗","带带我呗","来我队","你好，一起练级吗"],
            "trade":["这东西多少钱","你收不收材料"],
            "help":["打不过了，来帮我","救命啊"],
            "thanks":["谢谢啦"],"bye":["回见"],"unknown":["天气预报","this",""]
        }
        for key, texts in cases.items():
            for t in texts:

                assert retrieve(t)==key,(t,key,retrieve(t))

    def test_context(self):
        for mode in DATA['states']:
            for profile in DATA['profiles']:
                for t in list(DATA['examples'].values()):
                    key,msg=answer(t[0],profile,mode,25,17)
                    assert "？。" not in msg
                    assert (0<len(msg.encode('gbk'))<=156)
        assert "摆摊" in answer("组我","merchant","market",2,17)[1].replace("看摊","摆摊")
        assert "晚点" in answer("组我","fighter","fight",25,17)[1]
        assert "麦穗平原" in answer("坐标","casual","idle",25,17)[1]
        assert "17级" in answer("几级","grinder","train",25,17)[1]
        assert len({answer("在吗",p,"train",25,17)[1].split("。")[0] for p in DATA["profiles"]})==6
if __name__=="__main__":
    Chat().test_paraphrases()
    Chat().test_context()
    print("PASS retrieval, personality, state and GBK")
