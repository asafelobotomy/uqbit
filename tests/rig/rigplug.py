#VERSION: 1.0
# A fake search plugin for the rig: one magnet result and one page result whose torrent is on
# the rig's web server.
from novaprinter import prettyPrinter
from helpers import download_file

class rigplug(object):
    url = 'http://127.0.0.1:8099'
    name = 'Rig Plug'
    supported_categories = {'all': '0'}

    def download_torrent(self, info):
        print(download_file('http://127.0.0.1:8099/Rig%20Album.torrent'))

    def search(self, what, cat='all'):
        prettyPrinter({'link': open('/rig/magnet.txt').read().strip(), 'name': 'Rig Show S01 1080p', 'size': '7340032',
                       'seeds': '1234', 'leech': '56', 'engine_url': self.url, 'desc_link': self.url + '/show'})
        prettyPrinter({'link': self.url + '/page/album', 'name': 'Rig Album FLAC', 'size': '2097152',
                       'seeds': '42', 'leech': '7', 'engine_url': self.url, 'desc_link': self.url + '/album'})
