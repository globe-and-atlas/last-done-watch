var Clay = require('@rebble/clay');
new Clay([
  {type: 'heading', defaultValue: 'Last Done'},
  {type: 'input', messageKey: 'TaskOne', label: 'First task', defaultValue: 'Fed the dog', attributes: {maxlength: 24}},
  {type: 'input', messageKey: 'TaskTwo', label: 'Second task', defaultValue: 'Watered plants', attributes: {maxlength: 24}},
  {type: 'input', messageKey: 'TaskThree', label: 'Third task', defaultValue: 'Changed filter', attributes: {maxlength: 24}},
  {type: 'submit', defaultValue: 'Save'}
]);
