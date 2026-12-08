#!/usr/bin/env python3
"""Check the published tree and Xbox history added to the upstream fork."""
import json,pathlib,re,subprocess,sys
root=pathlib.Path(__file__).resolve().parent.parent
root = pathlib.Path(subprocess.check_output(["git", "-C", str(root), "rev-parse", "--show-toplevel"], text=True).strip())
def git(*args):return subprocess.check_output(['git','-C',str(root),*args])
blocked={'.png','.jpg','.jpeg','.gif','.bmp','.ico','.icns','.xpm','.svg','.webp','.tga','.pcx','.wav','.ogg','.mp3','.flac','.mid','.midi','.mp4','.mov','.avi','.zip','.7z','.rar','.tar','.gz','.bz2','.xz','.xbe','.exe','.dll','.obj','.o','.a','.lib','.pdf','.ttf','.otf','.map','.world','.tour'}
# Only upstream ancestry inherited when the fork was created is exempt.
upstream = "166dde1020cd024b19782a6068f8665beef54a94"
ancestor = subprocess.run(["git", "-C", str(root), "merge-base", "--is-ancestor", upstream, "HEAD"], capture_output=True)
revision_range = ["HEAD", "^" + upstream] if ancestor.returncode == 0 else ["HEAD"]
entries = set(git("rev-list", "--objects", *revision_range).decode().splitlines())
for line in git("ls-tree", "-r", "HEAD").decode().splitlines():
 meta, name = line.split("\t", 1)
 if meta.split()[1] == "blob": entries.add(meta.split()[2] + " " + name)
entries = sorted(entries)
errors=[];blobs=0
# One cat-file process avoids launching a command for every source blob.
ids=[e.split(' ',1)[0] for e in entries]
r=subprocess.run(['git','-C',str(root),'cat-file','--batch'],input=('\n'.join(ids)+'\n').encode(),capture_output=True,check=True);at=0
for entry in entries:
 oid,_,name=entry.partition(' ');end=r.stdout.index(b'\n',at);header=r.stdout[at:end].decode().split();size=int(header[2]);b=r.stdout[end+1:end+1+size];at=end+size+2
 if header[1]!='blob':continue
 blobs+=1
 if pathlib.PurePosixPath(name).suffix.lower() in blocked:errors.append(name+': media/archive/build extension')
 if b'\0' in b:errors.append(name+': binary NUL')
 try:b.decode('utf-8')
 except UnicodeDecodeError:
  # Upstream's original developer notes use a legacy text encoding.
  if (name, oid) != ('docs/development/TODO-0', '737ba2db6bcce2dd7ed2b453a45d46e7fbd41467'):
   errors.append(name+': non-UTF8')
 signature=rb'(data:(?:image|audio|video)/|GIT binary' rb' patch|iVBORw0K' rb'Ggo|/9j/4A' rb'AQ|/\* XPM \*/)'
 if re.search(signature,b):errors.append(name+': embedded media marker')
 if name.endswith('.patch'):
  for target in re.findall(rb'^\+\+\+ b/(.+)$',b,re.M):
   path=target.decode()
   if pathlib.PurePosixPath(path).suffix.lower() in blocked or path.startswith(('data/','docs/gfx/','resources/icons/')):errors.append(name+': asset patch target '+path)
for line in git('ls-tree','-r','HEAD').decode().splitlines():
 meta,name=line.split('\t',1)
 if (meta.startswith('160000 ') and name != 'data') or name.startswith(('data/','workspace/','repos/')):errors.append(name+': complete checkout/data/submodule must not be tracked')
print(json.dumps({'fork_commits':int(git('rev-list','--count',*revision_range)),'reachable_text_blobs_checked':blobs,'errors':errors},indent=2));sys.exit(bool(errors))
