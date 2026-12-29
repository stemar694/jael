import base64, hashlib, json, re
from pathlib import Path
assert list(Path("docs").iterdir()) == [Path("docs/index.html")]
page = Path('docs/index.html').read_text()
release, = json.loads(Path('installer/release.json').read_text())
assert release['product']=='FM-1_997'
assert release['version'] in page
assert release['file']=='JAEL-'+release['version']+'.fwsc'
data, = re.findall('octet-stream">([^<]+)',page)
blob = base64.b64decode(data,validate=True)
assert hashlib.sha256(blob).hexdigest()==release['sha256']
assert 'data:audio/wav;base64,UklG' in page
assert 'navigator.requestMIDIAccess' in page
assert not re.search('(/home/|@FIRMWARE@|@JS@|@ART@)',page)
print('Verified',release['file'],len(blob),'bytes')
