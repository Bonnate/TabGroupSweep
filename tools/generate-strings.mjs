import {readFileSync,writeFileSync} from 'node:fs';
const source=new URL('../desktop/shared/strings.json',import.meta.url);
const messages=JSON.parse(readFileSync(source,'utf8'));
const expected=Object.keys(messages.en).sort().join('|');
for(const [language,strings] of Object.entries(messages)){
 if(Object.keys(strings).sort().join('|')!==expected)throw new Error(`Translation keys differ: ${language}`);
}
writeFileSync(new URL('../desktop/shared/ui/strings.js',import.meta.url),'window.STRINGS='+JSON.stringify(messages)+';\n');
