"""Inline search box and per-table column filters for standalone HTML reports.

The generated CSS, toolbar markup and JavaScript are embedded in the HTML file
itself so the chain report and package comparison pages stay single files that
work offline with no external scripts."""

STYLE = (
    '.filter-bar{display:flex;flex-wrap:wrap;gap:8px;align-items:center;'
    'margin:12px 0;padding:10px;background:#fff;border:1px solid #d5dbe2;'
    'border-radius:5px;position:sticky;top:0;z-index:5}'
    '.filter-bar input,.filter-bar select{font:inherit;padding:5px 8px;'
    'border:1px solid #b8c2cc;border-radius:4px;background:#fff}'
    '.filter-bar input[type=search]{min-width:220px;flex:1 1 220px}'
    '.filter-bar .filter-count{font-size:.85rem;color:#4a5560}'
    '.col-filter{width:100%;box-sizing:border-box;font:inherit;'
    'font-size:.8rem;padding:3px 5px;border:1px solid #c3ccd5;'
    'border-radius:3px}'
    '.column-filters th{background:#f4f7fa}'
    '.filter-hidden{display:none}'
    '.csv-actions{margin:8px 0 2px;text-align:right}'
    '.csv-export{font:inherit;font-size:.82rem;padding:5px 10px;'
    'border:1px solid #9aa7b4;border-radius:4px;background:#eef2f6;'
    'color:#17202a;cursor:pointer}'
    '.csv-export:hover{background:#e2e8ee}'
)

TOOLBAR = (
    '<div class="filter-bar" id="table-filter-bar">'
    '<input type="search" id="table-search" '
    'placeholder="Search tables..." aria-label="Search tables">'
    '<select id="table-status-filter" aria-label="Filter by status">'
    '<option value="">All statuses</option>'
    '<option value="PASS">PASS</option>'
    '<option value="FAIL">FAIL</option>'
    '<option value="WARN">WARN / OVER BUDGET</option>'
    '<option value="SLOWEST">SLOWEST</option>'
    '</select>'
    '<span class="filter-count" id="table-filter-count"></span>'
    '</div>'
)

SCRIPT = r'''<script>
(function(){
  function filterableTables(){
    return Array.prototype.slice.call(
      document.querySelectorAll('table[data-filterable="true"]'));
  }
  function csvCell(value){
    var text = (value || '').replace(/\s+/g, ' ').trim();
    if(text.indexOf(',') !== -1 || text.indexOf('"') !== -1){
      text = '"' + text.replace(/"/g, '""') + '"';
    }
    return text;
  }
  function tableName(table){
    var headings = document.querySelectorAll('h2');
    var name = '';
    for(var i = 0; i < headings.length; i += 1){
      if(headings[i].compareDocumentPosition(table) &
         Node.DOCUMENT_POSITION_FOLLOWING){
        name = headings[i].textContent || '';
      }
    }
    name = name.trim().toLowerCase()
      .replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '');
    if(!name){
      var tables = Array.prototype.slice.call(
        document.querySelectorAll('table'));
      name = 'table-' + (tables.indexOf(table) + 1);
    }
    return name + '.csv';
  }
  function exportCsv(table){
    applyFilters();
    var lines = [];
    var headerRow = table.querySelector('thead tr:not(.column-filters)');
    if(headerRow){
      lines.push(Array.prototype.map.call(headerRow.children,
        function(cell){ return csvCell(cell.textContent); }).join(','));
    }
    var rows = Array.prototype.slice.call(
      table.querySelectorAll('tbody tr'));
    rows.forEach(function(row){
      if(row.classList.contains('filter-hidden')) return;
      lines.push(Array.prototype.map.call(row.children,
        function(cell){ return csvCell(cell.textContent); }).join(','));
    });
    var csv = lines.join('\r\n') + '\r\n';
    var blob = new Blob([csv], {type: 'text/csv;charset=utf-8'});
    var url = URL.createObjectURL(blob);
    var link = document.createElement('a');
    link.href = url;
    link.download = tableName(table);
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
    setTimeout(function(){ URL.revokeObjectURL(url); }, 0);
  }
  function addCsvButton(table){
    var actions = document.createElement('div');
    actions.className = 'csv-actions';
    var button = document.createElement('button');
    button.type = 'button';
    button.className = 'csv-export';
    button.textContent = 'Download CSV (visible rows)';
    button.addEventListener('click', function(){ exportCsv(table); });
    actions.appendChild(button);
    table.parentNode.insertBefore(actions, table);
  }
  function markTables(){
    var tables = document.querySelectorAll('table');
    Array.prototype.forEach.call(tables, function(table){
      var headerRow = table.querySelector('thead tr');
      if(!headerRow || table.getAttribute('data-filterable') === 'true') return;
      var headers = Array.prototype.slice.call(headerRow.children);
      if(!headers.length) return;
      table.setAttribute('data-filterable', 'true');
      var filterRow = document.createElement('tr');
      filterRow.className = 'column-filters';
      headers.forEach(function(cell, index){
        var th = document.createElement('th');
        var input = document.createElement('input');
        input.type = 'search';
        input.className = 'col-filter';
        input.placeholder = 'Filter';
        input.setAttribute('aria-label', 'Filter column');
        input.addEventListener('input', applyFilters);
        th.appendChild(input);
        filterRow.appendChild(th);
      });
      headerRow.parentNode.appendChild(filterRow);
      addCsvButton(table);
    });
  }
  function applyFilters(){
    var search = document.getElementById('table-search');
    var query = (search && search.value ? search.value : '').trim().toLowerCase();
    var statusSelect = document.getElementById('table-status-filter');
    var status = statusSelect ? statusSelect.value : '';
    var shown = 0;
    var total = 0;
    filterableTables().forEach(function(table){
      var filters = Array.prototype.slice.call(
        table.querySelectorAll('thead .column-filters input'));
      var rows = Array.prototype.slice.call(
        table.querySelectorAll('tbody tr'));
      rows.forEach(function(row){
        total += 1;
        var text = (row.textContent || '').toLowerCase();
        var upper = text.toUpperCase();
        var visible = true;
        if(query && text.indexOf(query) === -1) visible = false;
        if(visible && status){
          if(status === 'PASS' && upper.indexOf('PASS') === -1) visible = false;
          if(status === 'FAIL' && upper.indexOf('FAIL') === -1) visible = false;
          if(status === 'WARN' && upper.indexOf('WARNING') === -1 &&
             upper.indexOf('OVER BUDGET') === -1) visible = false;
          if(status === 'SLOWEST' &&
             upper.indexOf('SLOWEST') === -1) visible = false;
        }
        if(visible && filters.length){
          var cells = Array.prototype.slice.call(row.children);
          for(var i = 0; i < filters.length; i += 1){
            var value = (filters[i].value || '').trim().toLowerCase();
            if(!value) continue;
            var cellText = cells[i]
              ? (cells[i].textContent || '').toLowerCase() : '';
            if(cellText.indexOf(value) === -1){ visible = false; break; }
          }
        }
        if(visible){
          row.classList.remove('filter-hidden');
          shown += 1;
        } else {
          row.classList.add('filter-hidden');
        }
      });
    });
    var counter = document.getElementById('table-filter-count');
    if(counter){
      counter.textContent = 'Showing ' + shown + ' of ' + total + ' rows';
    }
  }
  function init(){
    if(!document.getElementById('table-search')) return;
    markTables();
    document.getElementById('table-search')
      .addEventListener('input', applyFilters);
    document.getElementById('table-status-filter')
      .addEventListener('change', applyFilters);
    applyFilters();
  }
  if(document.readyState === 'loading'){
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
</script>'''
